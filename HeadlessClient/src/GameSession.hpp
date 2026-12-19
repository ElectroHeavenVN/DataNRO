#pragma once

#include <cstdint>
#include <memory>
#include <queue>
#include <string>
#include <vector>
#include "FileWriter.hpp"
#include "GameData.hpp"
#include "GameEvents.hpp"
#include "Message.hpp"
#include "TcpClient.hpp"

class GameSession;

class MessageSender
{
public:
    virtual ~MessageSender() = default;
    explicit MessageSender(GameSession &session) : gameSession(&session) {}
    MessageSender() = default;
    void SetSession(GameSession &session) { gameSession = &session; }

protected:
    void _enqueueMessage(MessageSend &message);
    GameSession *gameSession = nullptr;
};

class MessageReceiver
{
public:
    virtual ~MessageReceiver() = default;
    explicit MessageReceiver(GameSession &session) : gameSession(&session) {}
    MessageReceiver() = default;
    void SetSession(GameSession &session) { gameSession = &session; }

    GameEvents &EventListeners() { return eventListeners; }
    const GameEvents &EventListeners() const { return eventListeners; }

    virtual void OnMessageReceived(MessageRecv &message) = 0;
    virtual void OnConnectionFail() {}
    virtual void OnDisconnected() {}
    virtual void OnConnectOK() {}

protected:
    void OnIPAddressListReceived(const std::string &ipList) const { eventListeners.OnIPAddressListReceived(ipList); }
    void OnDialogMessageReceived(const std::string &message) const { eventListeners.OnDialogMessageReceived(message); }
    void OnServerMessageReceived(const std::string &message) const { eventListeners.OnServerMessageReceived(message); }
    void OnServerAlertReceived(const std::string &alert) const { eventListeners.OnServerAlertReceived(alert); }
    void OnGameNotificationReceived(const std::string &notification) const { eventListeners.OnGameNotificationReceived(notification); }
    void OnServerChatReceived(const std::string &sender, const std::string &message) const { eventListeners.OnServerChatReceived(sender, message); }
    void OnPrivateChatReceived(const std::string &sender, const std::string &message) const { eventListeners.OnPrivateChatReceived(sender, message); }
    void OnServerNotificationReceived(const std::string &notification) const { eventListeners.OnServerNotificationReceived(notification); }
    void OnUnknownMessageReceived(const std::string &message) const { eventListeners.OnUnknownMessageReceived(message); }

    GameSession *gameSession = nullptr;
    GameEvents eventListeners;
};

class GameSession
{
public:
    GameSession() = default;
    GameSession(std::string host, uint16_t port,
                std::unique_ptr<MessageSender> sender,
                std::unique_ptr<MessageReceiver> receiver)
        : host(std::move(host)),
          port(port),
          messageSender(std::move(sender)),
          messageReceiver(std::move(receiver))
    {
        if (messageSender)
            messageSender->SetSession(*this);
        if (messageReceiver)
            messageReceiver->SetSession(*this);
    }

    GameSession(const GameSession &) = delete;
    GameSession &operator=(const GameSession &) = delete;

    GameSession(GameSession &&other) noexcept
        : client(std::move(other.client)),
          host(std::move(other.host)),
          port(other.port),
          encKey(std::move(other.encKey)),
          curR(other.curR),
          curW(other.curW),
          pendingMessages(std::move(other.pendingMessages)),
          isConnected(other.isConnected),
          data(std::move(other.data)),
          messageSender(std::move(other.messageSender)),
          messageReceiver(std::move(other.messageReceiver))
    {
        if (messageSender)
            messageSender->SetSession(*this);
        if (messageReceiver)
            messageReceiver->SetSession(*this);
        other.isConnected = false;
    }

    GameSession &operator=(GameSession &&other) noexcept
    {
        if (this == &other)
            return *this;
        Disconnect();
        host = std::move(other.host);
        port = other.port;
        client = std::move(other.client);
        encKey = std::move(other.encKey);
        curR = other.curR;
        curW = other.curW;
        pendingMessages = std::move(other.pendingMessages);
        isConnected = other.isConnected;
        data = std::move(other.data);
        messageSender = std::move(other.messageSender);
        messageReceiver = std::move(other.messageReceiver);
        if (messageSender)
            messageSender->SetSession(*this);
        if (messageReceiver)
            messageReceiver->SetSession(*this);
        other.isConnected = false;
        return *this;
    }

    ~GameSession() { Disconnect(); }

    bool Connect(int timeoutMs = 15000);
    bool Connect(const std::string &newHost, uint16_t newPort, int timeoutMs = 15000);
    void Disconnect();
    bool EnqueueMessage(MessageSend &message);
    void ClearMessageQueue();
    void Update();
    bool WaitForData(int timeoutMs);

    bool IsConnected() const { return isConnected; }
    bool HasEncKey() const { return !encKey.empty(); }
    const std::string &LastDisconnectReason() const { return lastDisconnectReason; }
    void ClearDisconnectReason() { lastDisconnectReason.clear(); }
    const std::string &Host() const { return host; }
    uint16_t Port() const { return port; }

    GameData &Data() { return data; }
    const GameData &Data() const { return data; }
    FileWriter &GetFileWriter() { return fileWriter; }
    const FileWriter &GetFileWriter() const { return fileWriter; }

    MessageSender &Sender() { return *messageSender; }
    MessageReceiver &Receiver() { return *messageReceiver; }

private:
    enum EncryptionType
    {
        NONE,
        ENC_SEND,
        ENC_RECV
    };

    void _processMsgQueue();
    void _processReceivedMessages();
    void _sendMessage(MessageSend &message);
    MessageRecv _readMessage();
    void _loadEncKey(MessageRecv &message);
    uint8_t _applyEncryption(uint8_t data, EncryptionType type);

    TcpClient client;
    std::string host;
    uint16_t port = 0;
    std::vector<uint8_t> encKey;
    uint8_t curR = 0;
    uint8_t curW = 0;
    std::queue<MessageSend> pendingMessages;
    bool isConnected = false;
    GameData data;
    FileWriter fileWriter{data};
    std::unique_ptr<MessageSender> messageSender;
    std::unique_ptr<MessageReceiver> messageReceiver;
    std::string lastDisconnectReason;
};
