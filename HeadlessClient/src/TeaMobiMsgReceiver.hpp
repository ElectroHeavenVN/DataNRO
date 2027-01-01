#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include "GameSession.hpp"
#include "JsonStream.hpp"
#include "Message.hpp"
#include "TeaMobiMsgSender.hpp"
#include "Utils.hpp"

class TeaMobiMsgReceiver : public MessageReceiver
{
public:
    TeaMobiMsgReceiver() : MessageReceiver() {}
    explicit TeaMobiMsgReceiver(GameSession &session) : MessageReceiver(session) {}

    void OnMessageReceived(MessageRecv &message) override
    {
        switch (message.Cmd())
        {
            case 0xE4: // MessageNotMap
            {
                uint8_t sub = message.ReadUInt8();
                switch (sub)
                {
                    case 6:
                        ReadMapData(message);
                        break;
                    case 7:
                        ReadSkillData(message);
                        break;
                    case 8:
                        ReadItemData(message);
                        break;
                    case 10:
                        ReadMapTemplate(message);
                        break;
                }
                break;
            }
            case 0xE8:
                ReadCurrentMapInfo(message);
                break;
            case 0xBD:
                ReadIcon(message);
                break;
            case 0xAE:
                ReadTileTypeAndIndex(message);
                break;
            case 0xA9:
                ReadCommonData(message);
                break;
            case 0xB6:
                ReadResource(message);
                break;
            case 0xB3:
                if (gameSession)
                    gameSession->Data().maxSmall = message.ReadInt16();
                break;
            case 0x0B:
                ReadMobTemplate(message);
                break;
            case 0x0C: // read_cmdExtraBig
            {
                uint8_t b = message.ReadUInt8();
                if (b == 0)
                    ReadItemData(message);
                break;
            }
            case 0xE3:
                if (message.ReadUInt8() != 2)
                    break;
                OnIPAddressListReceived(message.ReadString());
                break;
            case 0xE6:
                OnDialogMessageReceived(message.ReadString());
                break;
            case 0xE7:
                OnServerMessageReceived(message.ReadString());
                break;
            case 0x5E:
                OnServerAlertReceived(message.ReadString());
                break;
            case 0x5C:
            {
                std::string name = message.ReadString();
                std::string msg = message.ReadString();
                if (name.empty())
                {
                    OnGameNotificationReceived(msg);
                    break;
                }
                (void)message.ReadInt32(); // charId
                (void)message.ReadInt16(); // head
                (void)message.ReadInt16(); // headIcon
                (void)message.ReadInt16(); // body
                (void)message.ReadInt16(); // bag
                (void)message.ReadInt16(); // leg
                bool isChatServer = !message.ReadBool();
                if (isChatServer)
                    OnServerChatReceived(name, msg);
                else
                    OnPrivateChatReceived(name, msg);
                break;
            }
            case 0x5D:
                OnServerNotificationReceived(message.ReadString());
                break;
            case 0x23:
                OnUnknownMessageReceived(message.ReadString());
                break;
        }
    }

protected:
    static bool IsBlankImageHash(const std::string &hexUpper)
    {
        static constexpr std::array<const char *, 10> blankImageHashes = 
        {
            "110B964285DEB1A8D3D13562914E1E2B51F4799A85412884B481E0316358DF48",
            "A09E276301DE73E84A35169799AFEBC9B0DEE6EC73DB827BF97D604E76395433",
            "95DB5A048C9A4A9AB381FBD97CD7B724112FB11CDEC8E7A083AC2A366D2E9CF0",
            "98E76A0DC4C1570A127248D4C4B53C67D707A5AAEC265860AB982B95B277186B",
            "AD22C691212FC83D20DEE3F8004C429D6B65F7209CF5847343DE36114A662E53",
            "9AB8374E77865606A2426E3D22628F717914472431DE1D9D8EE9690D319850A0",
            "6F064B11007507ECEBB88B25C6B21A41E51189B079C5A30342C8DC8950019C0C",
            "42B601BC0D93DFCA6E350B46D113BF8E7FF9E40A87A0C57AB9B3C9C219062423",
            "A066239CA27FA4817CC47C4BDE33F837D019C44AEE751CD51989BAAA197C0D39",
            "9D3E18DD65F704F9590EC02FFD9F3ECD5CFBFD1510439B7CC4B2736D41EF892A"
        };
        for (const char *h : blankImageHashes)
        {
            if (hexUpper == h)
                return true;
        }
        return false;
    }

    void ReadMapData(MessageRecv &message)
    {
        if (!gameSession)
            return;
        GameData &data = gameSession->Data();
        (void)message.ReadUInt8();
        int16_t mapLength = message.ReadInt16();
        data.maps.clear();
        if (mapLength > 0)
        {
            data.maps.reserve(static_cast<size_t>(mapLength));
            for (int16_t i = 0; i < mapLength; ++i)
            {
                Map map;
                map.id = i;
                map.name = message.ReadString();
                data.maps.push_back(std::move(map));
            }
        }
        uint8_t npcCount = message.ReadUInt8();
        data.npcTemplates.assign(npcCount, NpcTemplate{});
        for (size_t i = 0; i < npcCount; ++i)
        {
            NpcTemplate &npcTemplate = data.npcTemplates[i];
            npcTemplate.npcTemplateId = static_cast<int>(i);
            npcTemplate.name = message.ReadString();
            npcTemplate.headId = message.ReadInt16();
            npcTemplate.bodyId = message.ReadInt16();
            npcTemplate.legId = message.ReadInt16();
            uint8_t menuCount = message.ReadUInt8();
            npcTemplate.menu.resize(menuCount);
            for (size_t j = 0; j < menuCount; ++j)
            {
                uint8_t optCount = message.ReadUInt8();
                npcTemplate.menu[j].resize(optCount);
                for (size_t k = 0; k < optCount; ++k)
                    npcTemplate.menu[j][k] = message.ReadString();
            }
        }
        int16_t mobCount = message.ReadInt16();
        if (mobCount < 0)
            mobCount = 0;
        data.mobTemplates.assign(static_cast<size_t>(mobCount), MobTemplate{});
        if (data.saveIcon)
            data.mobTemplateEffectData.assign(static_cast<size_t>(mobCount), EffectData{});
        else
            std::vector<EffectData>().swap(data.mobTemplateEffectData);
        for (int16_t i = 0; i < mobCount; ++i)
        {
            MobTemplate &mobTemplate = data.mobTemplates[static_cast<size_t>(i)];
            mobTemplate.mobTemplateId = i;
            mobTemplate.type = message.ReadInt8();
            mobTemplate.name = message.ReadString();
            mobTemplate.hp = message.ReadInt64();
            mobTemplate.rangeMove = message.ReadInt8();
            mobTemplate.speed = message.ReadInt8();
            mobTemplate.dartType = message.ReadInt8();
        }
    }

    void ReadSkillData(MessageRecv &message)
    {
        if (!gameSession)
            return;
        GameData &data = gameSession->Data();
        (void)message.ReadUInt8(); // vcSkill
        uint8_t skillOptionTemplateLength = message.ReadUInt8();
        for (uint8_t i = 0; i < skillOptionTemplateLength; ++i)
            (void)message.ReadString();
        uint8_t nClassCount = message.ReadUInt8();
        data.nClasses.assign(nClassCount, NClass{});
        for (size_t i = 0; i < nClassCount; ++i)
        {
            NClass &nClass = data.nClasses[i];
            nClass.classId = static_cast<int>(i);
            nClass.name = message.ReadString();
            uint8_t stCount = message.ReadUInt8();
            nClass.skillTemplates.resize(stCount);
            for (size_t j = 0; j < stCount; ++j)
            {
                SkillTemplate &skillTemplate = nClass.skillTemplates[j];
                skillTemplate.id = message.ReadInt8();
                skillTemplate.name = message.ReadString();
                skillTemplate.maxPoint = message.ReadInt8();
                skillTemplate.manaUseType = message.ReadInt8();
                skillTemplate.type = message.ReadInt8();
                skillTemplate.icon = message.ReadInt16();
                skillTemplate.damInfo = message.ReadString();
                skillTemplate.description = message.ReadString();
                uint8_t skillCount = message.ReadUInt8();
                skillTemplate.skills.resize(skillCount);
                for (size_t k = 0; k < skillCount; ++k)
                {
                    Skill &skill = skillTemplate.skills[k];
                    skill.skillId = message.ReadInt16();
                    skill.point = message.ReadInt8();
                    skill.powRequire = message.ReadInt64();
                    skill.manaUse = message.ReadInt16();
                    skill.coolDown = message.ReadInt32();
                    skill.dx = message.ReadInt16();
                    skill.dy = message.ReadInt16();
                    skill.maxFight = message.ReadInt8();
                    skill.damage = message.ReadInt16();
                    skill.price = message.ReadInt16();
                    skill.moreInfo = message.ReadString();
                }
            }
        }
    }
    void ReadItemData(MessageRecv &message)
    {
        if (!gameSession)
            return;
        GameData &data = gameSession->Data();
        (void)message.ReadUInt8();
        int8_t type = message.ReadInt8();
        if (type == 0)
        {
            int16_t count = message.ReadInt16();
            if (count < 0)
                count = 0;
            data.itemOptionTemplates.assign(static_cast<size_t>(count), ItemOptionTemplate{});
            for (int16_t i = 0; i < count; ++i)
            {
                ItemOptionTemplate &opt = data.itemOptionTemplates[static_cast<size_t>(i)];
                opt.id = i;
                opt.name = message.ReadString();
                opt.type = message.ReadInt8();
            }
        }
        else if (type == 1)
        {
            int16_t end = message.ReadInt16();
            data.itemTemplates.clear();
            if (end > 0)
            {
                data.itemTemplates.reserve(static_cast<size_t>(end));
                for (int16_t i = 0; i < end; ++i)
                {
                    ItemTemplate itemTemplate;
                    itemTemplate.id = i;
                    itemTemplate.type = message.ReadInt8();
                    itemTemplate.gender = message.ReadInt8();
                    itemTemplate.name = message.ReadString();
                    itemTemplate.description = message.ReadString();
                    itemTemplate.level = message.ReadInt8();
                    itemTemplate.strRequire = message.ReadInt32();
                    itemTemplate.icon = message.ReadInt16();
                    itemTemplate.part = message.ReadInt16();
                    itemTemplate.isUpToUp = message.ReadBool();
                    data.itemTemplates.push_back(std::move(itemTemplate));
                }
            }
        }
    }

    void ReadMapTemplate(MessageRecv &message)
    {
        if (!gameSession || !gameSession->Data().saveIcon)
            return;
        GameData &data = gameSession->Data();
        Map *map = data.mapToReceiveTemplate;
        if (!map)
            return;
        MapTemplate tpl;
        tpl.width = message.ReadUInt8();
        tpl.height = message.ReadUInt8();
        int count = tpl.width * tpl.height;
        tpl.maps.resize(static_cast<size_t>(count));
        for (int i = 0; i < count; ++i)
            tpl.maps[static_cast<size_t>(i)] = message.ReadUInt8();
        map->mapTemplate = std::move(tpl);
        data.mapToReceiveTemplate = nullptr;
    }

    void ReadTileTypeAndIndex(MessageRecv &message)
    {
        if (!gameSession || !gameSession->Data().saveIcon)
            return;
        uint8_t tileCount = message.ReadUInt8();
        std::vector<std::vector<int>> tileType(tileCount);
        std::vector<std::vector<std::vector<int>>> tileIndex(tileCount);
        for (size_t i = 0; i < tileCount; ++i)
        {
            uint8_t length = message.ReadUInt8();
            tileType[i].resize(length);
            tileIndex[i].resize(length);
            for (size_t j = 0; j < length; ++j)
            {
                tileType[i][j] = message.ReadInt32();
                uint8_t idxLen = message.ReadUInt8();
                tileIndex[i][j].resize(idxLen);
                for (size_t k = 0; k < idxLen; ++k)
                    tileIndex[i][j][k] = message.ReadUInt8();
            }
        }
        auto &fw = gameSession->GetFileWriter();
        std::error_code ec;
        std::filesystem::create_directories(fw.BaseDir(), ec);
        FileWriter::WriteStream(fw.BaseDir() / "TileTypeAndIndex.json", [&](std::ostream &os) {
            os << "{\"tileType\":[";
            for (size_t i = 0; i < tileType.size(); ++i)
            {
                if (i > 0)
                    os.put(',');
                JsonStream::WriteIntArray(os, tileType[i]);
            }
            os << "],\"tileIndex\":[";
            for (size_t i = 0; i < tileIndex.size(); ++i)
            {
                if (i > 0)
                    os.put(',');
                os.put('[');
                for (size_t j = 0; j < tileIndex[i].size(); ++j)
                {
                    if (j > 0)
                        os.put(',');
                    JsonStream::WriteIntArray(os, tileIndex[i][j]);
                }
                os.put(']');
            }
            os << "]}";
        });
    }

    void ReadCurrentMapInfo(MessageRecv &message)
    {
        (void)message.ReadUInt8(); // mapId
        (void)message.ReadInt8();  // planetId
        (void)message.ReadInt8();  // tileID
        (void)message.ReadInt8();  // bgID
        (void)message.ReadInt8();  // typeMap
        (void)message.ReadString(); // mapName
        (void)message.ReadInt8();  // zoneId
    }

    void ReadIcon(MessageRecv &message)
    {
        if (!gameSession || !gameSession->Data().saveIcon)
            return;
        static std::atomic<size_t> recvCount{0};
        static std::atomic<size_t> blankCount{0};
        static std::atomic<size_t> savedCount{0};
        int32_t iconId = message.ReadInt32();
        std::vector<uint8_t> bytes = message.ReadBytes();
        size_t r = ++recvCount;
        if (bytes.size() < 500)
        {
            std::string hash = Utils::Sha256HexUpper(bytes);
            if (IsBlankImageHash(hash))
            {
                size_t b = ++blankCount;
                if (b <= 5 || b % 100 == 0)
                    Logger::printf("[ReadIcon] id=%d size=%zu BLANK (recv=%zu saved=%zu blank=%zu)\n", iconId, bytes.size(), r, savedCount.load(), b);
                return;
            }
        }
        gameSession->GetFileWriter().WriteIcon(iconId, bytes);
        size_t s = ++savedCount;
        if (s <= 5 || s % 50 == 0)
            Logger::printf("[ReadIcon] id=%d size=%zu SAVED (recv=%zu saved=%zu blank=%zu)\n", iconId, bytes.size(), r, s, blankCount.load());
    }

    void ReadCommonData(MessageRecv &message)
    {
        if (!gameSession)
            return;
        GameData &data = gameSession->Data();
        (void)message.ReadUInt8();
        (void)message.SkipBytes(); // nr_dart
        (void)message.SkipBytes(); // nr_arrow
        (void)message.SkipBytes(); // nr_effect
        if (data.saveIcon)
        {
            std::vector<uint8_t> nr_image = message.ReadBytes();
            BufferedMessageRecv imageReader(0, nr_image);
            int16_t smallCount = imageReader.ReadInt16();
            if (smallCount < 0)
                smallCount = 0;
            auto &fw = gameSession->GetFileWriter();
            std::error_code ec;
            std::filesystem::create_directories(fw.BaseDir(), ec);
            FileWriter::WriteStream(fw.BaseDir() / "SmallImg.json", [&](std::ostream &os) 
            {
                os.put('[');
                for (int16_t i = 0; i < smallCount; ++i)
                {
                    if (i > 0)
                        os.put(',');
                    uint8_t c0 = imageReader.ReadUInt8();
                    int16_t c1 = imageReader.ReadInt16();
                    int16_t c2 = imageReader.ReadInt16();
                    int16_t c3 = imageReader.ReadInt16();
                    int16_t c4 = imageReader.ReadInt16();
                    os << '[' << static_cast<int>(c0) << ',' << c1 << ',' << c2 << ',' << c3 << ',' << c4 << ']';
                }
                os.put(']');
            });
        }
        else
            (void)message.SkipBytes(); // nr_image
        std::vector<uint8_t> nr_part = message.ReadBytes();
        (void)message.SkipBytes(); // nr_skill
        BufferedMessageRecv partReader(0, nr_part);
        int16_t partCount = partReader.ReadInt16();
        if (partCount < 0)
            partCount = 0;
        std::vector<Part> parts;
        parts.reserve(static_cast<size_t>(partCount));
        for (int16_t i = 0; i < partCount; ++i)
        {
            Part part(partReader.ReadInt8());
            for (size_t j = 0; j < part.pi.size(); ++j)
            {
                part.pi[j].id = partReader.ReadInt16();
                part.pi[j].dx = partReader.ReadInt8();
                part.pi[j].dy = partReader.ReadInt8();
            }
            parts.push_back(std::move(part));
        }
        data.parts = std::move(parts);
    }

    void ReadResource(MessageRecv &message)
    {
        if (!gameSession || !gameSession->Data().saveIcon)
            return;
        uint8_t b = message.ReadUInt8();
        switch (b)
        {
            case 0:
            {
                (void)message.ReadInt32(); // resVersion
                break;
            }
            case 1:
            {
                (void)message.ReadInt16(); // nBig
                static_cast<TeaMobiMsgSender &>(gameSession->Sender()).GetResource(2);
                break;
            }
            case 2:
            {
                std::string fileName = message.ReadString();
                std::vector<uint8_t> bytes = message.ReadBytes();
                size_t bigPos = fileName.find("Big");
                if (bigPos != std::string::npos)
                {
                    fileName = fileName.substr(bigPos);
                    gameSession->GetFileWriter().WriteBigIcon(fileName, bytes);
                }
                else
                {
                    size_t slashPos = fileName.find_last_of('/');
                    if (slashPos != std::string::npos)
                        fileName = fileName.substr(slashPos + 1);
                    gameSession->GetFileWriter().WriteResource(fileName, bytes);
                }
                break;
            }
            case 3:
            {
                (void)message.ReadInt32(); // newResVersion
                gameSession->Data().allResourceLoaded = true;
                break;
            }
        }
    }

    void ReadMobTemplate(MessageRecv &message)
    {
        if (!gameSession)
            return;
        if (!gameSession->Data().saveIcon)
        {
            (void)message.ReadInt16();
            (void)message.ReadUInt8();
            (void)message.SkipBytes();
            (void)message.SkipBytes();
            (void)message.ReadUInt8();
            return;
        }
        int16_t templateID = message.ReadInt16();
        uint8_t type = message.ReadUInt8();
        std::vector<uint8_t> dataBytes = message.ReadBytes();
        if (templateID >= 0 && static_cast<size_t>(templateID) < gameSession->Data().mobTemplateEffectData.size())
        {
            if (type == 0)
                ReadMobData(templateID, dataBytes);
            else
                ReadNewMobData(templateID, dataBytes, type);
        }
        std::vector<uint8_t> imgData = message.ReadBytes();
        gameSession->GetFileWriter().WriteMobImg(templateID, imgData);
        (void)message.ReadUInt8(); // typeData
    }

    void ReadMobData(int templateID, const std::vector<uint8_t> &dataBytes)
    {
        BufferedMessageRecv reader(0, dataBytes);
        int left = 0, top = 0, right = 0, bottom = 0;
        EffectData &effectData = gameSession->Data().mobTemplateEffectData[static_cast<size_t>(templateID)];
        uint8_t imgCount = reader.ReadUInt8();
        effectData.imgInfo.resize(imgCount);
        for (size_t i = 0; i < imgCount; ++i)
        {
            ImageInfo &imgInfo = effectData.imgInfo[i];
            imgInfo.id = reader.ReadInt8();
            imgInfo.x0 = reader.ReadUInt8();
            imgInfo.y0 = reader.ReadUInt8();
            imgInfo.w = reader.ReadUInt8();
            imgInfo.h = reader.ReadUInt8();
        }
        int16_t frameCount = reader.ReadInt16();
        if (frameCount < 0)
            frameCount = 0;
        effectData.frame.resize(static_cast<size_t>(frameCount));
        for (int16_t i = 0; i < frameCount; ++i)
        {
            Frame &f = effectData.frame[static_cast<size_t>(i)];
            uint8_t partCount = reader.ReadUInt8();
            f.dx.resize(partCount);
            f.dy.resize(partCount);
            f.idImg.resize(partCount);
            for (size_t j = 0; j < partCount; ++j)
            {
                f.dx[j] = reader.ReadInt16();
                f.dy[j] = reader.ReadInt16();
                f.idImg[j] = reader.ReadInt8();
                if (i == 0 && f.idImg[j] >= 0 && static_cast<size_t>(f.idImg[j]) < effectData.imgInfo.size())
                {
                    const ImageInfo &ii = effectData.imgInfo[static_cast<size_t>(f.idImg[j])];
                    if (left > f.dx[j])
                        left = f.dx[j];
                    if (top > f.dy[j])
                        top = f.dy[j];
                    if (right < f.dx[j] + ii.w)
                        right = f.dx[j] + ii.w;
                    if (bottom < f.dy[j] + ii.h)
                        bottom = f.dy[j] + ii.h;
                    effectData.width = right - left;
                    effectData.height = bottom - top;
                }
            }
        }
        int16_t arrLen = reader.ReadInt16();
        if (arrLen < 0)
            arrLen = 0;
        effectData.arrFrame.resize(static_cast<size_t>(arrLen));
        if (effectData.id >= 201)
        {
            int16_t index = 0;
            std::vector<int16_t> array(static_cast<size_t>(arrLen));
            size_t count = 0;
            bool flag = false;
            for (int16_t i = 0; i < arrLen; ++i)
            {
                effectData.arrFrame[static_cast<size_t>(i)] = reader.ReadInt16();
                int16_t val = effectData.arrFrame[static_cast<size_t>(i)];
                if (val + 500 >= 500)
                {
                    array[count++] = val;
                    flag = true;
                    continue;
                }
                index = static_cast<int16_t>(std::abs(val + 500));
                if (index >= 0 && index < 16)
                    effectData.anim_data[static_cast<size_t>(index)].assign(array.begin(), array.begin() + static_cast<std::ptrdiff_t>(count));
                count = 0;
            }
            if (!flag)
            {
                if (index >= 0 && index < 16)
                    effectData.anim_data[static_cast<size_t>(index)].assign(array.begin(), array.begin() + static_cast<std::ptrdiff_t>(count));
                return;
            }
            for (size_t i = 0; i < 16; ++i)
            {
                if (effectData.anim_data[i].empty())
                    effectData.anim_data[i] = effectData.anim_data[2];
            }
        }
        else
        {
            for (int16_t i = 0; i < arrLen; ++i)
                effectData.arrFrame[static_cast<size_t>(i)] = reader.ReadInt16();
        }
    }

    void ReadNewMobData(int templateID, const std::vector<uint8_t> &dataBytes, uint8_t typeRead)
    {
        BufferedMessageRecv reader(0, dataBytes);
        int left = 0, top = 0, right = 0, bottom = 0;
        EffectData &effectData = gameSession->Data().mobTemplateEffectData[static_cast<size_t>(templateID)];
        uint8_t imgCount = reader.ReadUInt8();
        effectData.imgInfo.resize(imgCount);
        for (size_t i = 0; i < imgCount; ++i)
        {
            ImageInfo &imgInfo = effectData.imgInfo[i];
            imgInfo.id = reader.ReadUInt8();
            if (typeRead == 1)
            {
                imgInfo.x0 = reader.ReadUInt8();
                imgInfo.y0 = reader.ReadUInt8();
            }
            else
            {
                imgInfo.x0 = reader.ReadInt16();
                imgInfo.y0 = reader.ReadInt16();
            }
            imgInfo.w = reader.ReadUInt8();
            imgInfo.h = reader.ReadUInt8();
        }
        int16_t frameCount = reader.ReadInt16();
        if (frameCount < 0)
            frameCount = 0;
        effectData.frame.resize(static_cast<size_t>(frameCount));
        for (int16_t i = 0; i < frameCount; ++i)
        {
            Frame &f = effectData.frame[static_cast<size_t>(i)];
            uint8_t partCount = reader.ReadUInt8();
            f.dx.resize(partCount);
            f.dy.resize(partCount);
            f.idImg.resize(partCount);
            for (size_t j = 0; j < partCount; ++j)
            {
                f.dx[j] = reader.ReadInt16();
                f.dy[j] = reader.ReadInt16();
                f.idImg[j] = reader.ReadInt8();
                if (i == 0 && f.idImg[j] >= 0 && static_cast<size_t>(f.idImg[j]) < effectData.imgInfo.size())
                {
                    const ImageInfo &ii = effectData.imgInfo[static_cast<size_t>(f.idImg[j])];
                    if (left > f.dx[j])
                        left = f.dx[j];
                    if (top > f.dy[j])
                        top = f.dy[j];
                    if (right < f.dx[j] + ii.w)
                        right = f.dx[j] + ii.w;
                    if (bottom < f.dy[j] + ii.h)
                        bottom = f.dy[j] + ii.h;
                    effectData.width = right - left;
                    effectData.height = bottom - top;
                }
            }
        }
        int16_t arrLen = reader.ReadInt16();
        if (arrLen < 0)
            arrLen = 0;
        effectData.arrFrame.resize(static_cast<size_t>(arrLen));
        for (int16_t i = 0; i < arrLen; ++i)
            effectData.arrFrame[static_cast<size_t>(i)] = reader.ReadInt16();
    }
};
