#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

struct NpcTemplate
{
    int npcTemplateId = 0;
    int headId = 0;
    int bodyId = 0;
    int legId = 0;
    std::string name;
    std::vector<std::vector<std::string>> menu;
};

struct ImageInfo
{
    int id = 0;
    int x = 0;
    int y = 0;
    int x0 = 0;
    int y0 = 0;
    int w = 0;
    int h = 0;
};

struct Frame
{
    int id = 0;
    std::vector<int16_t> dx;
    std::vector<int16_t> dy;
    std::vector<int8_t> idImg;
};

struct EffectData
{
    std::vector<ImageInfo> imgInfo;
    std::vector<Frame> frame;
    std::vector<int16_t> arrFrame;
    std::array<std::vector<int16_t>, 16> anim_data;
    int id = 0;
    int typeData = 0;
    int width = 0;
    int height = 0;
};

struct MobTemplate
{
    int mobTemplateId = 0;
    int rangeMove = 0;
    int speed = 0;
    int type = 0;
    int dartType = 0;
    int64_t hp = 0;
    std::string name;
};

struct ItemOptionTemplate
{
    int id = 0;
    int type = 0;
    std::string name;
};

struct ItemTemplate
{
    bool isUpToUp = false;
    int id = 0;
    int type = 0;
    int gender = 0;
    int level = 0;
    int strRequire = 0;
    int icon = 0;
    int part = 0;
    std::string name;
    std::string description;
};

struct Skill
{
    int point = 0;
    int maxFight = 0;
    int manaUse = 0;
    int skillId = 0;
    int dx = 0;
    int dy = 0;
    int damage = 0;
    int price = 0;
    int coolDown = 0;
    int64_t powRequire = 0;
    std::string moreInfo;
};

struct SkillTemplate
{
    int id = 0;
    int maxPoint = 0;
    int manaUseType = 0;
    int type = 0;
    int icon = 0;
    std::string name;
    std::string description;
    std::string damInfo;
    std::vector<Skill> skills;
};

struct NClass
{
    int classId = 0;
    std::string name;
    std::vector<SkillTemplate> skillTemplates;
};

struct MapTemplate
{
    int width = 0;
    int height = 0;
    std::vector<uint8_t> maps;
};

struct Map
{
    int id = 0;
    std::string name;
    std::optional<MapTemplate> mapTemplate;
};

struct PartImage
{
    int id = 0;
    int dx = 0;
    int dy = 0;
};

struct Part
{
    int type = 0;
    std::vector<PartImage> pi;

    Part() = default;
    explicit Part(int type) : type(type)
    {
        if (type == 0)
            pi.resize(3);
        else if (type == 1)
            pi.resize(17);
        else if (type == 2)
            pi.resize(14);
        else if (type == 3)
            pi.resize(2);
    }
};

class GameData
{
public:
    std::string path;
    bool saveIcon = false;
    std::vector<int> overwriteIconIDs;

    std::vector<NpcTemplate> npcTemplates;
    std::vector<MobTemplate> mobTemplates;
    std::vector<EffectData> mobTemplateEffectData;
    std::vector<ItemOptionTemplate> itemOptionTemplates;
    std::vector<NClass> nClasses;
    std::vector<Map> maps;
    Map *mapToReceiveTemplate = nullptr;
    std::vector<ItemTemplate> itemTemplates;
    std::vector<Part> parts;
    bool allResourceLoaded = false;
    int zoomLevel = 0;
    int16_t maxSmall = 0;

    const std::unordered_map<int, int> *mapTileIDs = nullptr;

    void Reset()
    {
        std::vector<NpcTemplate>().swap(npcTemplates);
        std::vector<MobTemplate>().swap(mobTemplates);
        std::vector<EffectData>().swap(mobTemplateEffectData);
        std::vector<ItemOptionTemplate>().swap(itemOptionTemplates);
        std::vector<NClass>().swap(nClasses);
        std::vector<Map>().swap(maps);
        mapToReceiveTemplate = nullptr;
        std::vector<ItemTemplate>().swap(itemTemplates);
        std::vector<Part>().swap(parts);
        maxSmall = 0;
        allResourceLoaded = false;
    }

    bool CanOverwriteIcon(int iconID) const
    {
        for (int id : overwriteIconIDs)
        {
            if (id == -1 || id == iconID)
                return true;
        }
        return false;
    }
};
