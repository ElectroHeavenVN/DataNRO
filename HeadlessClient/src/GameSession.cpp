#include "GameSession.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>

static constexpr std::array<uint8_t, 8> BIG_MSG_CMDs = {0xE0, 0xBE, 0x0B, 0xBD, 0xB6, 0xA9, 0x42, 0x0C};

bool GameSession::Connect(int timeoutMs)
{
    if (isConnected)
        return true;
    if (!client.Connect(host, port, timeoutMs))
    {
        lastDisconnectReason = client.LastError();
        if (messageReceiver)
            messageReceiver->OnConnectionFail();
        return false;
    }
    lastDisconnectReason.clear();
    encKey.clear();
    curR = 0;
    curW = 0;
    ClearMessageQueue();
    isConnected = true;
    MessageSend initMsg(0xE5); // -27
    _sendMessage(initMsg);
    if (isConnected && messageReceiver)
        messageReceiver->OnConnectOK();
    return isConnected;
}

bool GameSession::Connect(const std::string &newHost, uint16_t newPort, int timeoutMs)
{
    if (isConnected && host == newHost && port == newPort)
        return true;
    Disconnect();
    host = newHost;
    port = newPort;
    return Connect(timeoutMs);
}

void GameSession::Disconnect()
{
    if (!isConnected)
        return;
    if (lastDisconnectReason.empty() && !client.LastError().empty())
        lastDisconnectReason = client.LastError();
    isConnected = false;
    client.Stop();
    encKey.clear();
    curR = 0;
    curW = 0;
    ClearMessageQueue();
    if (messageReceiver)
        messageReceiver->OnDisconnected();
}

void GameSession::ClearMessageQueue()
{
    while (!pendingMessages.empty())
        pendingMessages.pop();
}

bool GameSession::EnqueueMessage(MessageSend &message)
{
    if (!isConnected)
        return false;
    if (!client.Connected())
    {
        Disconnect();
        return false;
    }
    pendingMessages.push(message);
    return true;
}

void GameSession::Update()
{
    if (!isConnected)
        return;
    if (!client.Connected())
    {
        Disconnect();
        return;
    }
    _processMsgQueue();
    if (!isConnected)
        return;
    _processReceivedMessages();
}

bool GameSession::WaitForData(int timeoutMs)
{
    if (!isConnected)
        return false;
    return client.WaitForData(timeoutMs);
}

void GameSession::_processMsgQueue()
{
    if (encKey.empty())
        return;
    while (isConnected && !pendingMessages.empty())
    {
        MessageSend message = pendingMessages.front();
        pendingMessages.pop();
        _sendMessage(message);
    }
}

void GameSession::_processReceivedMessages()
{
    while (isConnected && client.Available() > 0)
    {
        MessageRecv message = _readMessage();
        if (!isConnected)
            return;
        if (message.Cmd() == 0xE5) // -27
        {
            _loadEncKey(message);
            if (message.Position() < message.Length())
            {
                if (!client.SkipBytes(message.Length() - message.Position()))
                {
                    Disconnect();
                    return;
                }
            }
        }
        else
        {
            if (messageReceiver)
                messageReceiver->OnMessageReceived(message);
            if (message.HasReadError())
            {
                lastDisconnectReason = "message read error (cmd=0x" +
                    [&]() {
                        char buf[32];
                        std::snprintf(buf, sizeof(buf), "%02X, pos=%zu/%zu)", message.Cmd(), message.Position(), message.Length());
                        return std::string(buf);
                    }();
                if (!client.LastError().empty())
                    lastDisconnectReason += ": " + client.LastError();
                Disconnect();
                return;
            }
            size_t remaining = message.Length() - message.Position();
            uint8_t chunk[512];
            while (remaining > 0)
            {
                size_t n = remaining < sizeof(chunk) ? remaining : sizeof(chunk);
                if (!client.ReadBytes(chunk, n))
                {
                    Disconnect();
                    return;
                }
                for (size_t i = 0; i < n; ++i)
                    _applyEncryption(chunk[i], EncryptionType::ENC_RECV);
                remaining -= n;
            }
        }
    }
}

void GameSession::_sendMessage(MessageSend &message)
{
    std::vector<uint8_t> packet;
    packet.reserve(3 + message.Length());
    uint8_t cmd = _applyEncryption(message.Cmd(), EncryptionType::ENC_SEND);
    packet.push_back(cmd);
    uint16_t length = static_cast<uint16_t>(message.Length());
    if (encKey.empty())
    {
        packet.push_back(static_cast<uint8_t>(length & 0xFF));
        packet.push_back(static_cast<uint8_t>((length >> 8) & 0xFF));
    }
    else
    {
        packet.push_back(_applyEncryption(static_cast<uint8_t>((length >> 8) & 0xFF), EncryptionType::ENC_SEND));
        packet.push_back(_applyEncryption(static_cast<uint8_t>(length & 0xFF), EncryptionType::ENC_SEND));
    }
    const uint8_t *payload = message.Data();
    for (size_t i = 0; i < message.Length(); ++i)
        packet.push_back(_applyEncryption(payload[i], EncryptionType::ENC_SEND));
    if (!client.WriteBytes(packet.data(), packet.size()))
        Disconnect();
}

MessageRecv GameSession::_readMessage()
{
    int rawCmd = client.ReadByte();
    if (rawCmd < 0)
    {
        Disconnect();
        return MessageRecv::Empty();
    }
    uint8_t cmd = _applyEncryption(static_cast<uint8_t>(rawCmd), EncryptionType::ENC_RECV);
    uint32_t len = 0;
    if (std::find(BIG_MSG_CMDs.begin(), BIG_MSG_CMDs.end(), cmd) != BIG_MSG_CMDs.end())
    {
        // uint24
        uint8_t raw[3] = {0};
        if (!client.ReadBytes(raw, 3))
        {
            Disconnect();
            return MessageRecv::Empty();
        }
        uint8_t b1 = static_cast<uint8_t>(_applyEncryption(raw[0], EncryptionType::ENC_RECV) + 128);
        uint8_t b2 = static_cast<uint8_t>(_applyEncryption(raw[1], EncryptionType::ENC_RECV) + 128);
        uint8_t b3 = static_cast<uint8_t>(_applyEncryption(raw[2], EncryptionType::ENC_RECV) + 128);
        len = (static_cast<uint32_t>(b3) << 16) | (static_cast<uint32_t>(b2) << 8) | static_cast<uint32_t>(b1);
    }
    else
    {
        // uint16
        uint8_t raw[2] = {0};
        if (!client.ReadBytes(raw, 2))
        {
            Disconnect();
            return MessageRecv::Empty();
        }
        uint8_t b1 = _applyEncryption(raw[0], EncryptionType::ENC_RECV);
        uint8_t b2 = _applyEncryption(raw[1], EncryptionType::ENC_RECV);
        len = (static_cast<uint32_t>(b1) << 8) | static_cast<uint32_t>(b2);
    }
    return MessageRecv(cmd, &client, len, [this](uint8_t data) 
    {
        return this->_applyEncryption(data, EncryptionType::ENC_RECV);
    });
}

void GameSession::_loadEncKey(MessageRecv &message)
{
    uint8_t keyLength = message.ReadUInt8();
    if (keyLength == 0 || message.HasReadError())
        return;
    std::vector<uint8_t> key = message.ReadRawBytes(keyLength);
    if (key.size() != keyLength)
        return;
    for (size_t i = 0; i + 1 < keyLength; i++)
        key[i + 1] ^= key[i];
    encKey = std::move(key);
}

uint8_t GameSession::_applyEncryption(uint8_t data, EncryptionType type)
{
    if (encKey.empty() || type == NONE)
        return data;
    uint8_t encKeySize = static_cast<uint8_t>(encKey.size());
    if (type == ENC_SEND)
    {
        uint8_t index = curW;
        curW++;
        if (curW >= encKeySize)
            curW %= encKeySize;
        return data ^ encKey[index];
    }
    else if (type == ENC_RECV)
    {
        uint8_t index = curR;
        curR++;
        if (curR >= encKeySize)
            curR %= encKeySize;
        return data ^ encKey[index];
    }
    return data;
}

void MessageSender::_enqueueMessage(MessageSend &message)
{
    if (gameSession)
        gameSession->EnqueueMessage(message);
}
