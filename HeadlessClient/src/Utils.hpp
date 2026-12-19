#pragma once

#include <array>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <random>
#include <string>
#include <thread>
#include <vector>
#include "SHA256/SHA256.h"

class Utils
{
public:
    static uint64_t Millis()
    {
        using namespace std::chrono;
        return static_cast<uint64_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    }

    static void SleepMs(uint32_t ms)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    }

    static int RandomInt(int minInclusive, int maxExclusive)
    {
        if (maxExclusive <= minInclusive)
            return minInclusive;
        std::uniform_int_distribution<int> dist(minInclusive, maxExclusive - 1);
        return dist(_rng());
    }

    static std::string RandomHexStr(size_t length)
    {
        static constexpr char chars[] = "0123456789ABCDEF";
        std::string result(length, '\0');
        for (size_t i = 0; i < length; ++i)
            result[i] = chars[RandomInt(0, 16)];
        return result;
    }

    static std::string RandomStr(size_t length)
    {
        static constexpr char chars[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
        std::string result(length, '\0');
        for (size_t i = 0; i < length; ++i)
            result[i] = chars[RandomInt(0, 62)];
        return result;
    }

    static std::string UtcNowIso8601()
    {
        using namespace std::chrono;
        auto now = system_clock::now();
        auto secs = time_point_cast<seconds>(now);
        auto ns = duration_cast<nanoseconds>(now - secs).count();
        std::time_t tt = system_clock::to_time_t(secs);
        std::tm utcTm{};
        gmtime_r(&tt, &utcTm);
        // C# "O" format uses 7 fractional digits (100-ns ticks)
        long ticksFrac = static_cast<long>(ns / 100);
        char buf[40];
        std::snprintf(
            buf, sizeof(buf),
            "%04d-%02d-%02dT%02d:%02d:%02d.%07ldZ",
            utcTm.tm_year + 1900,
            utcTm.tm_mon + 1,
            utcTm.tm_mday,
            utcTm.tm_hour,
            utcTm.tm_min,
            utcTm.tm_sec,
            ticksFrac
        );
        return std::string(buf);
    }

    static std::string Sha256HexUpper(const std::vector<uint8_t> &input)
    {
        return Sha256HexUpper(input.data(), input.size());
    }

    static std::string Sha256HexUpper(const uint8_t *data, size_t len)
    {
        SHA256 sha;
        if (data && len > 0)
            sha.update(data, len);
        std::string hex = SHA256::toString(sha.digest());
        for (char &ch : hex)
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        return hex;
    }

private:
    static std::mt19937 &_rng()
    {
        thread_local std::mt19937 rng([]() 
        {
            std::random_device rd;
            uint64_t tidHash = static_cast<uint64_t>(std::hash<std::thread::id>{}(std::this_thread::get_id()));
            uint64_t seed = (
                static_cast<uint64_t>(rd()) << 32) ^
                static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()
            ) ^ tidHash;
            return static_cast<std::mt19937::result_type>(seed);
        }());
        return rng;
    }
};
