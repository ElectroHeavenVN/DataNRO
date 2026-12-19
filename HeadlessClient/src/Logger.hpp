#pragma once

#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <mutex>
#include <string>

class Logger
{
public:
    static void printf(const char *format, ...)
    {
        std::lock_guard<std::mutex> lock(_mutex());
        va_list args;
        va_start(args, format);
        std::vprintf(format, args);
        va_end(args);
        std::fflush(stdout);
    }

    static void print(const char *message) { printf("%s", message); }
    static void print(const std::string &message) { printf("%s", message.c_str()); }
    static void println(const char *message) { printf("%s\n", message); }
    static void println(const std::string &message) { printf("%s\n", message.c_str()); }

    static void error(const char *message)
    {
        std::lock_guard<std::mutex> lock(_mutex());
        std::time_t now = std::time(nullptr);
        std::tm tmNow{};
        localtime_r(&now, &tmNow);
        char timeBuf[32];
        std::strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", &tmNow);
        std::fprintf(stderr, "[%s] [ERROR] %s\n", timeBuf, message);
        std::fflush(stderr);
    }

    static void error(const std::string &message) { error(message.c_str()); }

private:
    static std::mutex &_mutex()
    {
        static std::mutex m;
        return m;
    }
};
