#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>
#include "GameData.hpp"
#include "Logger.hpp"

class FileWriter
{
public:
    explicit FileWriter(GameData &data) : data(data) {}

    std::filesystem::path BaseDir() const
    {
        std::filesystem::path p(data.path);
        std::filesystem::path parent = p.parent_path();
        return parent.empty() ? std::filesystem::path(".") : parent;
    }

    std::filesystem::path IconsDir() const { return BaseDir() / "Icons"; }
    std::filesystem::path BigIconsDir() const { return BaseDir() / "BigIcons"; }
    std::filesystem::path MobImgDir() const { return BaseDir() / "MobImg"; }
    std::filesystem::path ResourcesDir() const { return BaseDir() / "Resources"; }

    void WriteIcon(int iconId, const std::vector<uint8_t> &bytes) const
    {
        std::lock_guard<std::mutex> lock(_ioMutex());
        std::filesystem::path dir = IconsDir();
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        std::filesystem::path file = dir / (std::to_string(iconId) + ".png");
        if (!data.CanOverwriteIcon(iconId) && std::filesystem::exists(file, ec))
            return;
        WriteAllBytesUnlocked(file, bytes);
    }

    void WriteBigIcon(const std::string &fileName, const std::vector<uint8_t> &bytes) const
    {
        std::lock_guard<std::mutex> lock(_ioMutex());
        std::filesystem::path dir = BigIconsDir();
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        WriteAllBytesUnlocked(dir / (fileName + ".png"), bytes);
    }

    void WriteMobImg(int templateID, const std::vector<uint8_t> &bytes) const
    {
        std::lock_guard<std::mutex> lock(_ioMutex());
        std::filesystem::path dir = MobImgDir();
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        WriteAllBytesUnlocked(dir / (std::to_string(templateID) + ".png"), bytes);
    }

    void WriteResource(const std::string &name, const std::vector<uint8_t> &bytes) const
    {
        std::lock_guard<std::mutex> lock(_ioMutex());
        std::filesystem::path dir = ResourcesDir();
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        WriteAllBytesUnlocked(dir / name, bytes);
    }

    void DeleteTempFiles() const
    {
        std::lock_guard<std::mutex> lock(_ioMutex());
        std::error_code ec;
        std::filesystem::remove_all(BigIconsDir(), ec);
        std::filesystem::remove_all(MobImgDir(), ec);
        std::filesystem::remove_all(ResourcesDir(), ec);
    }

    static bool WriteAllBytes(const std::filesystem::path &path, const std::vector<uint8_t> &bytes)
    {
        std::lock_guard<std::mutex> lock(_ioMutex());
        return WriteAllBytesUnlocked(path, bytes);
    }

    static bool WriteAllText(const std::filesystem::path &path, const std::string &text)
    {
        std::lock_guard<std::mutex> lock(_ioMutex());
        std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
        if (!ofs)
        {
            Logger::printf("Failed to open file for writing: %s\n", path.string().c_str());
            return false;
        }
        if (!text.empty())
            ofs.write(text.data(), static_cast<std::streamsize>(text.size()));
        return static_cast<bool>(ofs);
    }

    template <typename WriterFn>
    static bool WriteStream(const std::filesystem::path &path, WriterFn &&writer)
    {
        std::lock_guard<std::mutex> lock(_ioMutex());
        std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
        if (!ofs)
        {
            Logger::printf("Failed to open file for writing: %s\n", path.string().c_str());
            return false;
        }
        writer(ofs);
        ofs.flush();
        return static_cast<bool>(ofs);
    }

private:
    static bool WriteAllBytesUnlocked(const std::filesystem::path &path, const std::vector<uint8_t> &bytes)
    {
        std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
        if (!ofs)
        {
            Logger::printf("Failed to open file for writing: %s\n", path.string().c_str());
            return false;
        }
        if (!bytes.empty())
            ofs.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        return static_cast<bool>(ofs);
    }

    static std::mutex &_ioMutex()
    {
        static std::mutex m;
        return m;
    }

    GameData &data;
};
