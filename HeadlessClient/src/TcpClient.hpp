#pragma once

#include <arpa/inet.h>
#include <array>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

class TcpClient
{
public:
    TcpClient() = default;
    ~TcpClient() { Stop(); }

    TcpClient(const TcpClient &) = delete;
    TcpClient &operator=(const TcpClient &) = delete;

    TcpClient(TcpClient &&other) noexcept
        : sockFd(other.sockFd),
          isConnected(other.isConnected),
          recvBuf(other.recvBuf),
          bufPos(other.bufPos),
          bufLen(other.bufLen)
    {
        other.sockFd = -1;
        other.isConnected = false;
        other.bufPos = 0;
        other.bufLen = 0;
    }

    TcpClient &operator=(TcpClient &&other) noexcept
    {
        if (this == &other)
            return *this;
        Stop();
        sockFd = other.sockFd;
        isConnected = other.isConnected;
        recvBuf = other.recvBuf;
        bufPos = other.bufPos;
        bufLen = other.bufLen;
        other.sockFd = -1;
        other.isConnected = false;
        other.bufPos = 0;
        other.bufLen = 0;
        return *this;
    }

    const std::string &LastError() const { return lastError; }

    bool Connect(const std::string &host, uint16_t port, int timeoutMs = 15000)
    {
        Stop();
        lastError.clear();
        struct addrinfo hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        std::string portStr = std::to_string(port);
        struct addrinfo *res = nullptr;
        int gai = ::getaddrinfo(host.c_str(), portStr.c_str(), &hints, &res);
        if (gai != 0 || !res)
            return false;
        int fd = -1;
        for (struct addrinfo *rp = res; rp != nullptr; rp = rp->ai_next)
        {
            fd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
            if (fd < 0)
                continue;
            int flags = ::fcntl(fd, F_GETFL, 0);
            if (flags < 0 || ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
            {
                ::close(fd);
                fd = -1;
                continue;
            }
            int rc = ::connect(fd, rp->ai_addr, rp->ai_addrlen);
            if (rc == 0)
                break;
            if (errno == EINPROGRESS)
            {
                struct pollfd pfd{};
                pfd.fd = fd;
                pfd.events = POLLOUT;
                int pr = ::poll(&pfd, 1, timeoutMs);
                if (pr > 0 && (pfd.revents & POLLOUT))
                {
                    int err = 0;
                    socklen_t errLen = sizeof(err);
                    if (::getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &errLen) == 0 && err == 0)
                        break;
                    lastError = std::string("connect SO_ERROR: ") + std::strerror(err);
                }
                else if (pr == 0)
                    lastError = "connect timeout";
                else
                    lastError = std::string("connect poll error: ") + std::strerror(errno);
            }
            else
                lastError = std::string("connect error: ") + std::strerror(errno);
            ::close(fd);
            fd = -1;
        }
        ::freeaddrinfo(res);
        if (fd < 0)
            return false;
        int nodelay = 1;
        ::setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof(nodelay));
        sockFd = fd;
        isConnected = true;
        bufPos = 0;
        bufLen = 0;
        return true;
    }

    void Stop()
    {
        if (sockFd >= 0)
        {
            ::close(sockFd);
            sockFd = -1;
        }
        isConnected = false;
        bufPos = 0;
        bufLen = 0;
    }

    bool Connected()
    {
        if (sockFd < 0 || !isConnected)
            return false;
        if (bufPos < bufLen)
            return true;
        struct pollfd pfd{};
        pfd.fd = sockFd;
        pfd.events = POLLIN | POLLERR | POLLHUP;
        int pr = ::poll(&pfd, 1, 0);
        if (pr < 0)
        {
            if (errno == EINTR)
                return true;
            lastError = std::string("poll error: ") + std::strerror(errno);
            Stop();
            return false;
        }
        if (pr > 0)
        {
            if (pfd.revents & POLLIN)
            {
                if (!_tryNonBlockingRecv())
                    return false;
                return true;
            }
            if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL))
            {
                lastError = "socket closed/error (POLLERR/POLLHUP)";
                Stop();
                return false;
            }
        }
        return true;
    }

    size_t Available()
    {
        if (sockFd < 0 || !isConnected)
            return 0;
        if (bufPos < bufLen)
            return bufLen - bufPos;
        _tryNonBlockingRecv();
        return (bufPos < bufLen) ? (bufLen - bufPos) : 0;
    }

    bool WaitForData(int timeoutMs)
    {
        if (sockFd < 0 || !isConnected)
            return false;
        if (bufPos < bufLen)
            return true;
        struct pollfd pfd{};
        pfd.fd = sockFd;
        pfd.events = POLLIN;
        int pr = ::poll(&pfd, 1, timeoutMs);
        if (pr < 0)
        {
            if (errno == EINTR)
                return false;
            Stop();
            return false;
        }
        if (pr == 0)
            return false;
        if (pfd.revents & (POLLERR | POLLNVAL))
        {
            Stop();
            return false;
        }
        return (pfd.revents & (POLLIN | POLLHUP)) != 0;
    }

    bool ReadBytes(uint8_t *out, size_t len, int timeoutMs = 15000)
    {
        if (len == 0)
            return true;
        if (sockFd < 0 || !isConnected || !out)
            return false;
        size_t totalRead = 0;
        while (totalRead < len)
        {
            if (bufPos < bufLen)
            {
                size_t avail = bufLen - bufPos;
                size_t toCopy = (len - totalRead < avail) ? (len - totalRead) : avail;
                std::memcpy(out + totalRead, recvBuf.data() + bufPos, toCopy);
                bufPos += toCopy;
                totalRead += toCopy;
                continue;
            }
            if (!_fillBuffer(timeoutMs))
                return false;
        }
        return true;
    }

    int ReadByte(int timeoutMs = 15000)
    {
        uint8_t b = 0;
        if (!ReadBytes(&b, 1, timeoutMs))
            return -1;
        return static_cast<int>(b);
    }

    bool SkipBytes(size_t len, int timeoutMs = 15000)
    {
        if (len == 0)
            return true;
        if (sockFd < 0 || !isConnected)
            return false;
        size_t remaining = len;
        while (remaining > 0)
        {
            if (bufPos < bufLen)
            {
                size_t avail = bufLen - bufPos;
                size_t toSkip = (remaining < avail) ? remaining : avail;
                bufPos += toSkip;
                remaining -= toSkip;
                continue;
            }
            if (!_fillBuffer(timeoutMs))
                return false;
        }
        return true;
    }

    bool WriteBytes(const uint8_t *data, size_t len, int timeoutMs = 15000)
    {
        if (len == 0)
            return true;
        if (sockFd < 0 || !isConnected || !data)
            return false;
        size_t totalSent = 0;
        while (totalSent < len)
        {
            ssize_t n = ::send(sockFd, data + totalSent, len - totalSent, MSG_NOSIGNAL);
            if (n > 0)
            {
                totalSent += static_cast<size_t>(n);
                continue;
            }
            if (n < 0 && errno == EINTR)
                continue;
            if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            {
                struct pollfd pfd{};
                pfd.fd = sockFd;
                pfd.events = POLLOUT;
                int pr = ::poll(&pfd, 1, timeoutMs);
                if (pr > 0 && (pfd.revents & POLLOUT))
                    continue;
                if (pr < 0 && errno == EINTR)
                    continue;
                lastError = (pr == 0) ? "send timeout" : (std::string("send poll error: ") + std::strerror(errno));
                Stop();
                return false;
            }
            lastError = std::string("send error: ") + std::strerror(errno);
            Stop();
            return false;
        }
        return true;
    }

private:
    bool _tryNonBlockingRecv()
    {
        bufPos = 0;
        bufLen = 0;
        while (true)
        {
            ssize_t n = ::recv(sockFd, recvBuf.data(), recvBuf.size(), 0);
            if (n > 0)
            {
                bufLen = static_cast<size_t>(n);
                return true;
            }
            if (n == 0)
            {
                lastError = "peer closed connection (EOF)";
                Stop();
                return false;
            }
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                return true;
            lastError = std::string("recv error: ") + std::strerror(errno);
            Stop();
            return false;
        }
    }

    bool _fillBuffer(int timeoutMs)
    {
        bufPos = 0;
        bufLen = 0;
        while (true)
        {
            ssize_t n = ::recv(sockFd, recvBuf.data(), recvBuf.size(), 0);
            if (n > 0)
            {
                bufLen = static_cast<size_t>(n);
                return true;
            }
            if (n == 0)
            {
                lastError = "peer closed connection (EOF)";
                Stop();
                return false;
            }
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                struct pollfd pfd{};
                pfd.fd = sockFd;
                pfd.events = POLLIN;
                int pr = ::poll(&pfd, 1, timeoutMs);
                if (pr > 0)
                    continue;
                if (pr < 0 && errno == EINTR)
                    continue;
                lastError = (pr == 0) ? "recv timeout" : (std::string("recv poll error: ") + std::strerror(errno));
                Stop();
                return false;
            }
            lastError = std::string("recv error: ") + std::strerror(errno);
            Stop();
            return false;
        }
    }

    int sockFd = -1;
    bool isConnected = false;
    std::array<uint8_t, 8192> recvBuf{};
    size_t bufPos = 0;
    size_t bufLen = 0;
    std::string lastError;
};
