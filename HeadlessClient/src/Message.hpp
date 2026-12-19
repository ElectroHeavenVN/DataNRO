#pragma once

#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "TcpClient.hpp"

class Message
{
public:
    explicit Message(uint8_t cmd) : cmd(cmd) {}
    virtual ~Message() = default;
    virtual inline size_t Length() const = 0;
    inline uint8_t Cmd() const { return cmd; }
    inline uint8_t Command() const { return cmd; }

protected:
    uint8_t cmd;
};

class MessageSend : public Message
{
public:
    MessageSend() : Message(0) {}
    explicit MessageSend(uint8_t cmd) : Message(cmd) {}

    inline const uint8_t *Data() const { return data.data(); }
    inline size_t Length() const override { return data.size(); }

    void WriteBool(bool value) { data.push_back(value ? 1 : 0); }
    void WriteInt8(int8_t value) { data.push_back(static_cast<uint8_t>(value)); }
    void WriteUInt8(uint8_t value) { data.push_back(value); }

    void WriteInt16(int16_t value)
    {
        data.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
        data.push_back(static_cast<uint8_t>(value & 0xFF));
    }

    void WriteUInt16(uint16_t value)
    {
        data.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
        data.push_back(static_cast<uint8_t>(value & 0xFF));
    }

    void WriteInt32(int32_t value)
    {
        for (int i = 3; i >= 0; --i)
            data.push_back(static_cast<uint8_t>((value >> (i * 8)) & 0xFF));
    }

    void WriteUInt32(uint32_t value)
    {
        for (int i = 3; i >= 0; --i)
            data.push_back(static_cast<uint8_t>((value >> (i * 8)) & 0xFF));
    }

    void WriteInt64(int64_t value)
    {
        for (int i = 7; i >= 0; --i)
            data.push_back(static_cast<uint8_t>((value >> (i * 8)) & 0xFF));
    }

    void WriteUInt64(uint64_t value)
    {
        for (int i = 7; i >= 0; --i)
            data.push_back(static_cast<uint8_t>((value >> (i * 8)) & 0xFF));
    }

    void WriteRawBytes(const std::vector<uint8_t> &bytes) { WriteRawBytes(bytes.data(), bytes.size()); }
    void WriteRawBytes(const uint8_t *bytes, size_t length)
    {
        if (bytes && length > 0)
            data.insert(data.end(), bytes, bytes + length);
    }

    void WriteBytes(const std::vector<uint8_t> &bytes)
    {
        WriteBytes(bytes.data(), static_cast<uint32_t>(bytes.size()));
    }

    void WriteBytes(const uint8_t *bytes, uint32_t length)
    {
        WriteUInt32(length);
        if (bytes && length > 0)
            data.insert(data.end(), bytes, bytes + length);
    }

    void WriteString(const char *str)
    {
        if (!str)
        {
            WriteUInt16(0);
            return;
        }
        WriteString(str, static_cast<uint16_t>(std::strlen(str)));
    }

    void WriteString(const std::string &str)
    {
        WriteString(str.data(), static_cast<uint16_t>(str.size()));
    }

    void WriteString(const std::string &str, uint16_t length)
    {
        WriteString(str.data(), length);
    }

    void WriteString(const char *str, uint16_t length)
    {
        WriteUInt16(length);
        for (uint16_t i = 0; i < length; ++i)
            data.push_back(static_cast<uint8_t>(str[i]));
    }

private:
    std::vector<uint8_t> data;
};

class BufferedMessageRecv : public Message
{
public:
    BufferedMessageRecv(uint8_t cmd, std::shared_ptr<std::vector<uint8_t>> inputData)
        : Message(cmd), data(std::move(inputData)) {}

    BufferedMessageRecv(uint8_t cmd, const std::vector<uint8_t> &inputData)
        : Message(cmd), data(std::make_shared<std::vector<uint8_t>>(inputData)) {}

    inline const uint8_t *Data() const { return data ? data->data() : nullptr; }
    inline size_t Length() const override { return data ? data->size() : 0; }
    inline size_t Position() const { return pos; }
    inline size_t Available() const { return (data && pos <= data->size()) ? (data->size() - pos) : 0; }
    void Rewind() { pos = 0; }

    bool Seek(size_t position)
    {
        if (!data || position > data->size())
            return false;
        pos = position;
        return true;
    }

    bool ReadBool() { return ReadUInt8() != 0; }

    int8_t ReadInt8() { return static_cast<int8_t>(ReadUInt8()); }
    uint8_t ReadUInt8()
    {
        if (!_checkSize(1))
            return 0;
        return (*data)[pos++];
    }

    int16_t ReadInt16() { return static_cast<int16_t>(ReadUInt16()); }
    uint16_t ReadUInt16()
    {
        if (!_checkSize(2))
            return 0;
        uint16_t value = (static_cast<uint16_t>((*data)[pos]) << 8) | static_cast<uint16_t>((*data)[pos + 1]);
        pos += 2;
        return value;
    }

    int32_t ReadInt32() { return static_cast<int32_t>(ReadUInt32()); }
    uint32_t ReadUInt32()
    {
        if (!_checkSize(4))
            return 0;
        uint32_t value = 0;
        for (int i = 0; i < 4; ++i)
            value = (value << 8) | static_cast<uint32_t>((*data)[pos + i]);
        pos += 4;
        return value;
    }

    int64_t ReadInt64() { return static_cast<int64_t>(ReadUInt64()); }
    uint64_t ReadUInt64()
    {
        if (!_checkSize(8))
            return 0;
        uint64_t value = 0;
        for (int i = 0; i < 8; ++i)
            value = (value << 8) | static_cast<uint64_t>((*data)[pos + i]);
        pos += 8;
        return value;
    }

    std::vector<uint8_t> ReadBytes() { return ReadRawBytes(ReadUInt32()); }
    bool SkipBytes() { return SkipRawBytes(ReadUInt32()); }
    bool SkipRawBytes(size_t skipLen)
    {
        if (!_checkSize(skipLen))
            return false;
        pos += skipLen;
        return true;
    }

    std::vector<uint8_t> ReadRawBytes(size_t length)
    {
        if (!_checkSize(length))
            return {};
        std::vector<uint8_t> bytes(data->begin() + pos, data->begin() + pos + length);
        pos += length;
        return bytes;
    }

    std::string ReadString()
    {
        uint16_t length = ReadUInt16();
        if (!_checkSize(length))
            return {};
        std::string result(reinterpret_cast<const char *>(data->data() + pos), length);
        pos += length;
        return result;
    }

private:
    bool _checkSize(size_t size) const { return data && pos + size <= data->size(); }

    size_t pos = 0;
    std::shared_ptr<std::vector<uint8_t>> data;
};

class MessageRecv : public Message
{
public:
    using applyEncryptionFunc = std::function<uint8_t(uint8_t)>;

    MessageRecv(uint8_t cmd, TcpClient *stream, size_t length, applyEncryptionFunc applyEncryption)
        : Message(cmd), stream(stream), length(length), applyEncryption(std::move(applyEncryption)) {}

    size_t Position() const { return pos; }
    inline size_t Length() const override { return length; }
    inline size_t Available() const { return (pos <= length) ? (length - pos) : 0; }
    bool HasReadError() const { return readError; }

    bool ReadBool() { return ReadUInt8() != 0; }

    int8_t ReadInt8() { return static_cast<int8_t>(ReadUInt8()); }
    uint8_t ReadUInt8() { return _checkSize(1) ? _readNext() : 0; }

    int16_t ReadInt16() { return static_cast<int16_t>(ReadUInt16()); }
    uint16_t ReadUInt16()
    {
        if (!_checkSize(2))
            return 0;
        uint8_t high = _readNext();
        uint8_t low = _readNext();
        return (static_cast<uint16_t>(high) << 8) | static_cast<uint16_t>(low);
    }

    int32_t ReadInt32() { return static_cast<int32_t>(ReadUInt32()); }
    uint32_t ReadUInt32()
    {
        if (!_checkSize(4))
            return 0;
        uint32_t value = 0;
        for (int i = 0; i < 4; ++i)
            value = (value << 8) | static_cast<uint32_t>(_readNext());
        return value;
    }

    int64_t ReadInt64() { return static_cast<int64_t>(ReadUInt64()); }
    uint64_t ReadUInt64()
    {
        if (!_checkSize(8))
            return 0;
        uint64_t value = 0;
        for (int i = 0; i < 8; ++i)
            value = (value << 8) | static_cast<uint64_t>(_readNext());
        return value;
    }

    std::vector<uint8_t> ReadBytes() { return ReadRawBytes(ReadUInt32()); }
    bool SkipBytes() { return SkipRawBytes(ReadUInt32()); }
    bool SkipRawBytes(size_t skipLen)
    {
        if (!_checkSize(skipLen))
            return false;
        if (skipLen == 0)
            return true;
        if (!applyEncryption)
        {
            if (!stream || !stream->SkipBytes(skipLen))
            {
                readError = true;
                pos = length;
                return false;
            }
            pos += skipLen;
            return true;
        }
        uint8_t chunk[512];
        size_t remaining = skipLen;
        while (remaining > 0)
        {
            size_t n = remaining < sizeof(chunk) ? remaining : sizeof(chunk);
            if (!stream || !stream->ReadBytes(chunk, n))
            {
                readError = true;
                pos = length;
                return false;
            }
            for (size_t i = 0; i < n; ++i)
                (void)applyEncryption(chunk[i]);
            pos += n;
            remaining -= n;
        }
        return true;
    }

    std::vector<uint8_t> ReadRawBytes(size_t readLen)
    {
        if (!_checkSize(readLen))
            return {};
        std::vector<uint8_t> bytes(readLen);
        if (readLen > 0)
        {
            if (!stream || !stream->ReadBytes(bytes.data(), readLen))
            {
                readError = true;
                pos = length;
                return {};
            }
            if (applyEncryption)
            {
                for (size_t i = 0; i < readLen; ++i)
                    bytes[i] = applyEncryption(bytes[i]);
            }
            pos += readLen;
        }
        return bytes;
    }

    std::string ReadString()
    {
        uint16_t strLen = ReadUInt16();
        if (!_checkSize(strLen))
            return {};
        std::string result(strLen, '\0');
        if (strLen > 0)
        {
            if (!stream || !stream->ReadBytes(reinterpret_cast<uint8_t *>(&result[0]), strLen))
            {
                readError = true;
                pos = length;
                return {};
            }
            if (applyEncryption)
            {
                for (uint16_t i = 0; i < strLen; ++i)
                    result[i] = static_cast<char>(applyEncryption(static_cast<uint8_t>(result[i])));
            }
            pos += strLen;
        }
        return result;
    }

    static inline MessageRecv Empty() { return MessageRecv(); }

    BufferedMessageRecv ToBufferedMessage()
    {
        if (pos != 0)
            return BufferedMessageRecv(0, nullptr);
        auto data = std::make_shared<std::vector<uint8_t>>(ReadRawBytes(length));
        return BufferedMessageRecv(cmd, data);
    }

private:
    MessageRecv() : Message(0), stream(nullptr), length(0) {}

    bool _checkSize(size_t size) const { return !readError && pos + size <= length; }

    uint8_t _readNext()
    {
        if (pos >= length || !stream || readError)
            return 0;
        uint8_t data = 0;
        if (!stream->ReadBytes(&data, 1))
        {
            readError = true;
            pos = length;
            return 0;
        }
        if (applyEncryption)
            data = applyEncryption(data);
        pos++;
        return data;
    }

    size_t pos = 0;
    TcpClient *stream = nullptr;
    size_t length = 0;
    applyEncryptionFunc applyEncryption;
    bool readError = false;
};
