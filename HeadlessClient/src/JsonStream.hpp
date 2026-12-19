#pragma once

#include <cstdint>
#include <cstdio>
#include <ostream>
#include <string>
#include <vector>
#include "GameData.hpp"

namespace JsonStream
{
    inline void WriteEscapedString(std::ostream &os, const std::string &s)
    {
        static constexpr char hex[] = "0123456789abcdef";
        os.put('"');
        const size_t n = s.size();
        size_t i = 0;
        while (i < n)
        {
            uint8_t c = static_cast<uint8_t>(s[i]);
            if (c < 0x80)
            {
                switch (c)
                {
                    case '"': os.write("\\\"", 2); break;
                    case '\\': os.write("\\\\", 2); break;
                    case '\b': os.write("\\b", 2); break;
                    case '\f': os.write("\\f", 2); break;
                    case '\n': os.write("\\n", 2); break;
                    case '\r': os.write("\\r", 2); break;
                    case '\t': os.write("\\t", 2); break;
                    default:
                        if (c < 0x20)
                        {
                            char esc[6] = {'\\', 'u', '0', '0', hex[(c >> 4) & 0xF], hex[c & 0xF]};
                            os.write(esc, 6);
                        }
                        else
                        {
                            os.put(static_cast<char>(c));
                        }
                        break;
                }
                ++i;
            }
            else
            {
                size_t seqLen = 0;
                if (c >= 0xC2 && c <= 0xDF && i + 1 < n)
                {
                    uint8_t c1 = static_cast<uint8_t>(s[i + 1]);
                    if ((c1 & 0xC0) == 0x80)
                        seqLen = 2;
                }
                else if (c >= 0xE0 && c <= 0xEF && i + 2 < n)
                {
                    uint8_t c1 = static_cast<uint8_t>(s[i + 1]);
                    uint8_t c2 = static_cast<uint8_t>(s[i + 2]);
                    bool validLead = !((c == 0xE0 && c1 < 0xA0) || (c == 0xED && c1 >= 0xA0));
                    if (validLead && (c1 & 0xC0) == 0x80 && (c2 & 0xC0) == 0x80)
                        seqLen = 3;
                }
                else if (c >= 0xF0 && c <= 0xF4 && i + 3 < n)
                {
                    uint8_t c1 = static_cast<uint8_t>(s[i + 1]);
                    uint8_t c2 = static_cast<uint8_t>(s[i + 2]);
                    uint8_t c3 = static_cast<uint8_t>(s[i + 3]);
                    bool validLead = !((c == 0xF0 && c1 < 0x90) || (c == 0xF4 && c1 > 0x8F));
                    if (validLead && (c1 & 0xC0) == 0x80 && (c2 & 0xC0) == 0x80 && (c3 & 0xC0) == 0x80)
                        seqLen = 4;
                }
                if (seqLen > 0)
                {
                    os.write(s.data() + i, static_cast<std::streamsize>(seqLen));
                    i += seqLen;
                }
                else
                {
                    os.write("\xEF\xBF\xBD", 3);
                    ++i;
                }
            }
        }
        os.put('"');
    }

    template <typename T>
    inline void WriteIntArray(std::ostream &os, const std::vector<T> &arr)
    {
        os.put('[');
        for (size_t i = 0; i < arr.size(); ++i)
        {
            if (i > 0)
                os.put(',');
            os << static_cast<long long>(arr[i]);
        }
        os.put(']');
    }

    inline void WriteStringArray(std::ostream &os, const std::vector<std::string> &arr)
    {
        os.put('[');
        for (size_t i = 0; i < arr.size(); ++i)
        {
            if (i > 0)
                os.put(',');
            WriteEscapedString(os, arr[i]);
        }
        os.put(']');
    }

    inline void WriteItem(std::ostream &os, const Map &v)
    {
        os << "{\"id\":" << v.id << ",\"name\":";
        WriteEscapedString(os, v.name);
        os.put('}');
    }

    inline void WriteItem(std::ostream &os, const NpcTemplate &v)
    {
        os << "{\"npcTemplateId\":" << v.npcTemplateId
           << ",\"headId\":" << v.headId
           << ",\"bodyId\":" << v.bodyId
           << ",\"legId\":" << v.legId
           << ",\"name\":";
        WriteEscapedString(os, v.name);
        os << ",\"menu\":[";
        for (size_t i = 0; i < v.menu.size(); ++i)
        {
            if (i > 0)
                os.put(',');
            WriteStringArray(os, v.menu[i]);
        }
        os << "]}";
    }

    inline void WriteItem(std::ostream &os, const MobTemplate &v)
    {
        os << "{\"mobTemplateId\":" << v.mobTemplateId
           << ",\"rangeMove\":" << v.rangeMove
           << ",\"speed\":" << v.speed
           << ",\"type\":" << v.type
           << ",\"dartType\":" << v.dartType
           << ",\"hp\":" << v.hp
           << ",\"name\":";
        WriteEscapedString(os, v.name);
        os.put('}');
    }

    inline void WriteItem(std::ostream &os, const ItemOptionTemplate &v)
    {
        os << "{\"id\":" << v.id
           << ",\"type\":" << v.type
           << ",\"name\":";
        WriteEscapedString(os, v.name);
        os.put('}');
    }

    inline void WriteItem(std::ostream &os, const ItemTemplate &v)
    {
        os << "{\"isUpToUp\":" << (v.isUpToUp ? "true" : "false")
           << ",\"id\":" << v.id
           << ",\"type\":" << v.type
           << ",\"gender\":" << v.gender
           << ",\"level\":" << v.level
           << ",\"strRequire\":" << v.strRequire
           << ",\"icon\":" << v.icon
           << ",\"part\":" << v.part
           << ",\"name\":";
        WriteEscapedString(os, v.name);
        os << ",\"description\":";
        WriteEscapedString(os, v.description);
        os.put('}');
    }

    inline void WriteItem(std::ostream &os, const Skill &v)
    {
        os << "{\"point\":" << v.point
           << ",\"maxFight\":" << v.maxFight
           << ",\"manaUse\":" << v.manaUse
           << ",\"skillId\":" << v.skillId
           << ",\"dx\":" << v.dx
           << ",\"dy\":" << v.dy
           << ",\"damage\":" << v.damage
           << ",\"price\":" << v.price
           << ",\"coolDown\":" << v.coolDown
           << ",\"powRequire\":" << v.powRequire
           << ",\"moreInfo\":";
        WriteEscapedString(os, v.moreInfo);
        os.put('}');
    }

    inline void WriteItem(std::ostream &os, const SkillTemplate &v)
    {
        os << "{\"id\":" << v.id
           << ",\"maxPoint\":" << v.maxPoint
           << ",\"manaUseType\":" << v.manaUseType
           << ",\"type\":" << v.type
           << ",\"icon\":" << v.icon
           << ",\"name\":";
        WriteEscapedString(os, v.name);
        os << ",\"description\":";
        WriteEscapedString(os, v.description);
        os << ",\"damInfo\":";
        WriteEscapedString(os, v.damInfo);
        os << ",\"skills\":[";
        for (size_t i = 0; i < v.skills.size(); ++i)
        {
            if (i > 0)
                os.put(',');
            WriteItem(os, v.skills[i]);
        }
        os << "]}";
    }

    inline void WriteItem(std::ostream &os, const NClass &v)
    {
        os << "{\"classId\":" << v.classId << ",\"name\":";
        WriteEscapedString(os, v.name);
        os << ",\"skillTemplates\":[";
        for (size_t i = 0; i < v.skillTemplates.size(); ++i)
        {
            if (i > 0)
                os.put(',');
            WriteItem(os, v.skillTemplates[i]);
        }
        os << "]}";
    }

    inline void WriteItem(std::ostream &os, const PartImage &v)
    {
        os << "{\"id\":" << v.id << ",\"dx\":" << v.dx << ",\"dy\":" << v.dy << '}';
    }

    inline void WriteItem(std::ostream &os, const Part &v)
    {
        os << "{\"type\":" << v.type << ",\"pi\":[";
        for (size_t i = 0; i < v.pi.size(); ++i)
        {
            if (i > 0)
                os.put(',');
            WriteItem(os, v.pi[i]);
        }
        os << "]}";
    }

    inline void WriteItem(std::ostream &os, const ImageInfo &v)
    {
        os << "{\"id\":" << v.id
           << ",\"x\":" << v.x
           << ",\"y\":" << v.y
           << ",\"x0\":" << v.x0
           << ",\"y0\":" << v.y0
           << ",\"w\":" << v.w
           << ",\"h\":" << v.h
           << '}';
    }

    inline void WriteItem(std::ostream &os, const Frame &v)
    {
        os << "{\"id\":" << v.id << ",\"dx\":";
        WriteIntArray(os, v.dx);
        os << ",\"dy\":";
        WriteIntArray(os, v.dy);
        os << ",\"idImg\":";
        WriteIntArray(os, v.idImg);
        os.put('}');
    }

    inline void WriteItem(std::ostream &os, const EffectData &v)
    {
        os << "{\"imgInfo\":[";
        for (size_t i = 0; i < v.imgInfo.size(); ++i)
        {
            if (i > 0)
                os.put(',');
            WriteItem(os, v.imgInfo[i]);
        }
        os << "],\"frame\":[";
        for (size_t i = 0; i < v.frame.size(); ++i)
        {
            if (i > 0)
                os.put(',');
            WriteItem(os, v.frame[i]);
        }
        os << "],\"arrFrame\":";
        WriteIntArray(os, v.arrFrame);
        os << ",\"anim_data\":[";
        for (size_t i = 0; i < v.anim_data.size(); ++i)
        {
            if (i > 0)
                os.put(',');
            WriteIntArray(os, v.anim_data[i]);
        }
        os << "],\"id\":" << v.id
           << ",\"typeData\":" << v.typeData
           << ",\"width\":" << v.width
           << ",\"height\":" << v.height
           << '}';
    }

    template <typename T>
    inline void WriteArray(std::ostream &os, const std::vector<T> &items)
    {
        os.put('[');
        for (size_t i = 0; i < items.size(); ++i)
        {
            if (i > 0)
                os.put(',');
            WriteItem(os, items[i]);
        }
        os.put(']');
    }
} // namespace JsonStream
