#pragma once

#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>
#include "GameSession.hpp"
#include "Message.hpp"

class TeaMobiMsgSender : public MessageSender
{
public:
    TeaMobiMsgSender() : MessageSender() {}
    explicit TeaMobiMsgSender(GameSession &session) : MessageSender(session) {}

    // Teleport to player with the given ID.
    // The current player must equip the Yardrat disguise.
    virtual void GotoPlayer(int32_t id)
    {
        MessageSend message(0x12); // 18
        message.WriteInt32(id);
        _enqueueMessage(message);
    }

    virtual void AndroidPack(const char *androidPack)
    {
        MessageSend message(0x7E); // 126
        message.WriteString(androidPack);
        _enqueueMessage(message);
    }

    // Provide character registration information.
    // Information correctness is not verified.
    virtual void CharInfo(
        const char *day, const char *month, const char *year, const char *address,
        const char *cmnd, const char *dayCmnd, const char *noiCapCmnd,
        const char *sdt, const char *name)
    {
        MessageSend message(0x2A); // 42
        message.WriteString(day);
        message.WriteString(month);
        message.WriteString(year);
        message.WriteString(address);
        message.WriteString(cmnd);
        message.WriteString(dayCmnd);
        message.WriteString(noiCapCmnd);
        message.WriteString(sdt);
        message.WriteString(name);
        _enqueueMessage(message);
    }

    virtual void CheckAd(int8_t status)
    {
        MessageSend message(0xD4); // -44
        message.WriteInt8(status);
        _enqueueMessage(message);
    }

    // Actions: 1 = combine
    virtual void Combine(uint8_t action, const std::vector<int8_t> &indexUIs)
    {
        MessageSend message(0xAF); // -81
        message.WriteUInt8(action);
        if (action == 1)
        {
            message.WriteUInt8(static_cast<uint8_t>(indexUIs.size()));
            for (int8_t indexUI : indexUIs)
                message.WriteInt8(indexUI);
        }
        _enqueueMessage(message);
    }

    // Actions:
    // 0 = request trade
    // 1 = accept trade request
    // 2 = add item to trade
    // 3 = cancel trade
    // 4 = remove item from trade
    // 5 = lock trade
    // 7 = confirm trade
    //
    // To add an item to the trade, provide the index and quantity.
    // To add gold to the trade, set index to -1 and provide the amount in quantity.
    // For other actions, set the playerID, index, and quantity to -1.
    virtual void Trade(uint8_t action, int32_t playerID, int8_t index, int32_t quantity)
    {
        MessageSend message(0xAA); // -86
        message.WriteUInt8(action);
        if (action == 0 || action == 1)
            message.WriteInt32(playerID);
        else if (action == 2)
        {
            message.WriteInt8(index);
            message.WriteInt32(quantity);
        }
        else if (action == 4)
            message.WriteInt8(index);
        _enqueueMessage(message);
    }

    virtual void SendClientInput(const std::vector<std::string> &inputs)
    {
        MessageSend message(0x83); // -125
        message.WriteUInt8(static_cast<uint8_t>(inputs.size()));
        for (const std::string &input : inputs)
            message.WriteString(input);
        _enqueueMessage(message);
    }

    virtual void SpeacialSkill(uint8_t index = 0)
    {
        MessageSend message(0x70); // 112
        message.WriteUInt8(index);
        _enqueueMessage(message);
    }

    // Solve captcha returned by server, character by character.
    virtual void MobCapcha(unsigned char ch)
    {
        MessageSend message(0xAB); // -85
        // in the c# code only the low byte is sent
        message.WriteInt8(0);
        message.WriteUInt8(ch);
        _enqueueMessage(message);
    }

    // Actions:
    // 0 = get friend list
    // 1 = add friend
    // 2 = remove friend
    virtual void Friend(uint8_t action, int32_t playerId = -1)
    {
        MessageSend message(0xB0); // -80
        message.WriteUInt8(action);
        if (playerId != -1)
            message.WriteInt32(playerId);
        _enqueueMessage(message);
    }

    virtual void GetAchievement(int8_t index)
    {
        MessageSend message(0xB4); // -76
        message.WriteInt8(index);
        _enqueueMessage(message);
    }

    // Get player menu for the given player ID.
    virtual void GetPlayerMenu(int32_t playerID)
    {
        MessageSend message(0xB1); // -79
        message.WriteInt32(playerID);
        _enqueueMessage(message);
    }

    virtual void ClanImage(int8_t id)
    {
        MessageSend message(0xC2); // -62
        message.WriteInt8(id);
        _enqueueMessage(message);
    }

    // Use currently selected skill without a target.
    // Status: ???
    virtual void SkillNotFocus(uint8_t status)
    {
        MessageSend message(0xD3); // -45
        message.WriteUInt8(status);
        _enqueueMessage(message);
    }

    // Donate a senzu bean to the requested member.
    // id: target message ID to donate
    virtual void ClanDonate(int32_t id)
    {
        MessageSend message(0xCA); // -54
        message.WriteInt32(id);
        _enqueueMessage(message);
    }

    // Types:
    // 0 = send chat message
    // 1 = request 5 senzu beans
    // 2 = join clan (???)
    virtual void ClanMessage(uint8_t type, const char *text, int32_t clanID)
    {
        MessageSend message(0xCD); // -51
        message.WriteUInt8(type);
        if (type == 0)
            message.WriteString(text);
        else if (type == 2)
            message.WriteInt32(clanID);
        _enqueueMessage(message);
    }

    // Types:
    // 0: Use item
    // 1: Remove item from inventory
    // ???
    virtual void UseItem(int8_t type = -1, int8_t where = -1, int8_t index = -1, int16_t templateId = -1)
    {
        MessageSend message(0xD5); // -43
        message.WriteInt8(type);
        message.WriteInt8(where);
        message.WriteInt8(index);
        if (index != -1)
            message.WriteInt16(templateId);
        _enqueueMessage(message);
    }

    // Actions: 1 = approve, 2 = reject
    // id: clan message ID
    virtual void ReviewClanJoinRequest(int32_t id, uint8_t action)
    {
        MessageSend message(0xCF); // -49
        message.WriteInt32(id);
        message.WriteUInt8(action);
        _enqueueMessage(message);
    }

    // Request clan members info for the given clan ID.
    virtual void ClanMember(int32_t id)
    {
        MessageSend message(0xCE); // -50
        message.WriteInt32(id);
        _enqueueMessage(message);
    }

    // Search for clans.
    virtual void SearchClan(const char *name)
    {
        MessageSend message(0xD1); // -47
        message.WriteString(name);
        _enqueueMessage(message);
    }

    // Change role of a clan member.
    // Roles:
    // 0 = leader
    // 1 = co-leader
    // 2 = member
    // -1 = remove from clan
    virtual void ClanRemote(int32_t id, int8_t role)
    {
        MessageSend message(0xC8); // -56
        message.WriteInt32(id);
        message.WriteInt8(role);
        _enqueueMessage(message);
    }

    // Leave the current clan.
    virtual void LeaveClan()
    {
        MessageSend message(0xC9); // -55
        _enqueueMessage(message);
    }

    // Invite a player to a clan.
    // Actions:
    // 0 = invite (require playerID)
    // 1 = accept invite (require clanID and invite code)
    // 2 = reject invite (require clanID and invite code)
    virtual void ClanInvite(uint8_t action, int32_t playerID = -1, int32_t clanID = -1, int32_t code = -1)
    {
        MessageSend message(0xC7); // -57
        message.WriteUInt8(action);
        if (action == 0)
            message.WriteInt32(playerID);
        else if (action == 1 || action == 2)
        {
            message.WriteInt32(clanID);
            message.WriteInt32(code);
        }
        _enqueueMessage(message);
    }

    // Actions:
    // 1 = create clan
    // 2 = commit clan creation (icon, name)
    // 3 = change clan info
    // 4 = commit clan changes (icon, slogan)
    virtual void GetClan(uint8_t action, int16_t imgID = -1, const char *text = "")
    {
        MessageSend message(0xD2); // -46
        message.WriteUInt8(action);
        if (action == 2 || action == 4)
        {
            message.WriteInt16(imgID);
            message.WriteString(text);
        }
        _enqueueMessage(message);
    }

    virtual void UpdateCaption(uint8_t gender)
    {
        MessageSend message(0xD7); // -41
        message.WriteUInt8(gender);
        _enqueueMessage(message);
    }

    // Equip/unequip/move item.
    // Types:
    // 0 = move item from chest to inventory
    // 1 = move item from inventory to chest
    // 2 = equip item from chest
    // 3 = unequip item to chest
    // 4 = equip item from inventory
    // 5 = unequip item to inventory
    // 6 = equip item from inventory to disciple/pet
    // 7 = unequip item from disciple/pet to inventory
    // index: item index in the source (chest/equipped slots+inventory/pet)
    virtual void GetItem(uint8_t type, int8_t index)
    {
        MessageSend message(0xD8); // -40
        message.WriteUInt8(type);
        message.WriteInt8(index);
        _enqueueMessage(message);
    }

    virtual const char *ClientPlatform() const = 0;
    virtual const char *ClientVersion() const = 0;

    // Send information about the client device to the server.
    // Must be called after initial connection and before login.
    virtual void SetClientType(
        uint8_t typeClient = 4, uint8_t zoomLevel = 1, uint32_t width = 720,
        uint32_t height = 320, bool isQwerty = true, bool isTouch = true)
    {
        MessageSend message = MessageNotLogin(2);
        message.WriteUInt8(typeClient);
        message.WriteUInt8(zoomLevel);
        message.WriteUInt8(0);
        message.WriteUInt32(width);
        message.WriteUInt32(height);
        message.WriteBool(isQwerty);
        message.WriteBool(isTouch);
        message.WriteString(std::string(ClientPlatform()) + "|" + ClientVersion());
        message.WriteUInt16(sizeof(INFO));
        message.WriteRawBytes(INFO, sizeof(INFO));
        _enqueueMessage(message);
    }

    // May be useful for ping check.
    virtual void SendCheckController()
    {
        MessageSend message(0x88); // -120
        _enqueueMessage(message);
    }

    // May be useful for ping check.
    virtual void SendCheckMap()
    {
        MessageSend message(0x87); // -121
        _enqueueMessage(message);
    }

    // Login to the server.
    virtual void Login(const char *username, const char *password, bool registered)
    {
        MessageSend message = MessageNotLogin(0);
        message.WriteString(username);
        message.WriteString(password);
        message.WriteString(ClientVersion());
        message.WriteBool(!registered);
        _enqueueMessage(message);
    }

    virtual void Login(const std::string &username, const std::string &password, bool registered)
    {
        Login(username.c_str(), password.c_str(), registered);
    }

    // Register account (bind the unregistered account with a username and password).
    virtual void RequestRegister(const char *username, const char *password, const char *userAo = "", const char *passAo = "a")
    {
        MessageSend message = MessageNotLogin(1);
        message.WriteString(username);
        message.WriteString(password);
        if (userAo && std::strlen(userAo) > 0)
        {
            message.WriteString(userAo);
            message.WriteString(passAo);
        }
        _enqueueMessage(message);
    }

    // Request to change map if the player is close to a waypoint.
    virtual void RequestChangeMap()
    {
        MessageSend message(0xE9); // -23
        _enqueueMessage(message);
    }

    // Types:
    // 1 = open menu
    // 2 = load the senzu bean tree (called when loading the home map)
    virtual void MagicTree(uint8_t type)
    {
        MessageSend message(0xDE); // -34
        message.WriteUInt8(type);
        _enqueueMessage(message);
    }

    // Request to change zone.
    virtual void RequestChangeZone(uint8_t zoneId)
    {
        MessageSend message(0x15); // 21
        message.WriteUInt8(zoneId);
        _enqueueMessage(message);
    }

    virtual void CheckMMove(int32_t second)
    {
        MessageSend message(0xB2); // -78
        message.WriteInt32(second);
        _enqueueMessage(message);
    }

    // Move player to the given coordinates.
    // Types:
    // 0 = walk
    // 1 = fly
    virtual void Move(int16_t cx, int16_t cy, uint8_t type)
    {
        MessageSend message(0xF9); // -7
        message.WriteUInt8(type);
        message.WriteInt16(cx);
        message.WriteInt16(cy);
        _enqueueMessage(message);
    }

    // Move player to the given X coordinate.
    // Y coordinate is the current Y position.
    // Types:
    // 0 = walk
    // 1 = fly
    virtual void Move(int16_t cx, uint8_t type)
    {
        MessageSend message(0xF9); // -7
        message.WriteUInt8(type);
        message.WriteInt16(cx);
        _enqueueMessage(message);
    }

    // Create a new character with the given name, gender, and hair style.
    // Gender:
    // 0 = Earth
    // 1 = Namekian
    // 2 = Saiyan
    // Hair style is limited to 3 options per gender.
    virtual void CreateChar(const char *name, uint8_t gender, uint8_t hair)
    {
        MessageSend message(0xE4); // -28
        message.WriteUInt8(2);
        message.WriteString(name);
        message.WriteUInt8(gender);
        message.WriteUInt8(hair);
        _enqueueMessage(message);
    }

    virtual void RequestMobTemplate(int16_t mobTemplateId)
    {
        MessageSend message(0x0B); // 11
        message.WriteInt16(mobTemplateId);
        _enqueueMessage(message);
    }

    // Actions:
    // 0 = sell (type: 0 = equipped item, 1 = inventory item, id: item index)
    // 1 = confirm sale (type and id returned by server)
    virtual void SaleItem(uint8_t action, int8_t type, int16_t id)
    {
        MessageSend message(0x07); // 7
        message.WriteUInt8(action);
        message.WriteInt8(type);
        message.WriteInt16(id);
        _enqueueMessage(message);
    }

    // Buy item from shop, or process lucky spin items.
    // Types:
    // 0 = buy item with templateID id using gold
    // 1 = buy item with templateID id using gem
    // * For lucky spin:
    // 0 = receive item at index id
    // 1 = delete item at index id
    // 2 = receive all items
    virtual void BuyItem(uint8_t type, int16_t id, uint16_t quantity)
    {
        MessageSend message(0x06); // 6
        message.WriteUInt8(type);
        message.WriteInt16(id);
        if (quantity > 1)
            message.WriteUInt16(quantity);
        _enqueueMessage(message);
    }

    // Select skill with the given template ID.
    virtual void SelectSkill(uint16_t skillTemplateID)
    {
        MessageSend message(0x22); // 34
        message.WriteUInt16(skillTemplateID);
        _enqueueMessage(message);
    }

    virtual void GetEffData(int16_t id)
    {
        MessageSend message(0xBE); // -66
        message.WriteInt16(id);
        _enqueueMessage(message);
    }

    // Request zones information of the current map.
    virtual void OpenUIZone()
    {
        MessageSend message(0x1D); // 29
        _enqueueMessage(message);
    }

    // Confirm menu selection with the given NPC ID and selection index.
    // NPC menu must be currently open.
    virtual void ConfirmMenu(uint16_t npcID, uint8_t select)
    {
        MessageSend message(0x20); // 32
        message.WriteUInt16(npcID);
        message.WriteUInt8(select);
        _enqueueMessage(message);
    }

    // Open menu of the given NPC ID.
    virtual void OpenMenu(uint16_t npcId)
    {
        MessageSend message(0x21); // 33
        message.WriteUInt16(npcId);
        _enqueueMessage(message);
    }

    // Open menu of the given NPC ID and select the given menu and option ID.
    virtual void Menu(uint8_t npcId, uint8_t menuId, uint8_t optionID)
    {
        MessageSend message(0x16); // 22
        message.WriteUInt8(npcId);
        message.WriteUInt8(menuId);
        message.WriteUInt8(optionID);
        _enqueueMessage(message);
    }

    virtual void MenuID(int16_t menuID)
    {
        MessageSend message(0x1B); // 27
        message.WriteInt16(menuID);
        _enqueueMessage(message);
    }

    virtual void TextBoxID(int16_t menuID, const char *str)
    {
        MessageSend message(0x58); // 88
        message.WriteInt16(menuID);
        message.WriteString(str);
        _enqueueMessage(message);
    }

    // Maybe unused
    virtual void CrystalCollectLock(const std::vector<int8_t> &indexUIs)
    {
        MessageSend message(0x0D); // 13
        for (int8_t idx : indexUIs)
            message.WriteInt8(idx);
        _enqueueMessage(message);
    }

    // Maybe unused
    virtual void AcceptInviteTrade(int32_t playerMapId)
    {
        MessageSend message(0x25); // 37
        message.WriteInt32(playerMapId);
        _enqueueMessage(message);
    }

    // Maybe unused
    virtual void CancelInviteTrade()
    {
        MessageSend message(0x32); // 50
        _enqueueMessage(message);
    }

    // Attack mobs with the given IDs.
    // cdir: the current direction of the player (-1 = left, 1 = right).
    virtual void SendMobAttack(const std::vector<int8_t> &mobIDs, int8_t cdir = 1)
    {
        MessageSend message(0x36); // 54
        for (int8_t mobID : mobIDs)
            message.WriteInt8(mobID);
        message.WriteInt8(cdir);
        _enqueueMessage(message);
    }

    // Attack mobs created by the "Summon" skill.
    // cdir: the current direction of the player (-1 = left, 1 = right).
    virtual void SendMobMeAttack(const std::vector<int32_t> &mobIDs, int8_t cdir = 1)
    {
        MessageSend message(0x36); // 54
        for (int32_t mobID : mobIDs)
        {
            message.WriteInt8(-1);
            message.WriteInt32(mobID);
        }
        message.WriteInt8(cdir);
        _enqueueMessage(message);
    }

    // Attack both kind of mobs (normal and created by the "Summon" skill).
    // cdir: the current direction of the player (-1 = left, 1 = right).
    virtual void SendMobsAttack(const std::vector<int8_t> &mobIDs, const std::vector<int32_t> &mobMeIDs, int8_t cdir = 1)
    {
        MessageSend message(0x36); // 54
        for (int8_t mobID : mobIDs)
            message.WriteInt8(mobID);
        for (int32_t mobID : mobMeIDs)
        {
            message.WriteInt8(-1);
            message.WriteInt32(mobID);
        }
        message.WriteInt8(cdir);
        _enqueueMessage(message);
    }

    // Attack players with the given IDs.
    // cdir: the current direction of the player (-1 = left, 1 = right).
    virtual void SendPlayerAttack(const std::vector<int32_t> &playerIDs, int8_t cdir = 1)
    {
        MessageSend message(0xC4); // -60
        for (int32_t playerID : playerIDs)
            message.WriteInt32(playerID);
        message.WriteInt8(cdir);
        _enqueueMessage(message);
    }

    // Attack both players and mobs.
    // type: main target type (1 = mob, 2 = other player).
    // cdir: the current direction of the player (-1 = left, 1 = right).
    virtual void SendPlayerAndMobAttack(
        const std::vector<int8_t> &mobIDs, const std::vector<int32_t> &playerIDs, uint8_t type, int8_t cdir = 1)
    {
        MessageSend message;
        if (type == 1)
            message = MessageSend(0xFC); // -4
        else if (type == 2)
            message = MessageSend(0x43); // 67
        else
            return; // invalid type
        message.WriteUInt8(static_cast<uint8_t>(mobIDs.size()));
        for (int8_t mobID : mobIDs)
            message.WriteInt8(mobID);
        for (int32_t playerID : playerIDs)
            message.WriteInt32(playerID);
        message.WriteInt8(cdir);
        _enqueueMessage(message);
    }

    // Pick up item from the ground with the given item ID in the map.
    virtual void PickItem(int16_t itemMapId)
    {
        MessageSend message(0xEC); // -20
        message.WriteInt16(itemMapId);
        _enqueueMessage(message);
    }

    // Return to home from dead state.
    virtual void ReturnTownFromDead()
    {
        MessageSend message(0xF1); // -15
        _enqueueMessage(message);
    }

    // Revive from dead state. Cost: 1 gem.
    virtual void WakeUpFromDead()
    {
        MessageSend message(0xF0); // -16
        _enqueueMessage(message);
    }

    // Send chat message to all players in the current map.
    virtual void Chat(const char *text)
    {
        MessageSend message(0x2C); // 44
        message.WriteString(text);
        _enqueueMessage(message);
    }

    virtual void UpdateData()
    {
        MessageSend message(0xA9); // -87
        _enqueueMessage(message);
    }

    virtual void UpdateMap()
    {
        MessageSend message = MessageNotMap(6);
        _enqueueMessage(message);
    }

    virtual void UpdateSkill()
    {
        MessageSend message = MessageNotMap(7);
        _enqueueMessage(message);
    }

    virtual void UpdateItem()
    {
        MessageSend message = MessageNotMap(8);
        _enqueueMessage(message);
    }

    // Acknowledge that the game client is ready.
    virtual void ClientOk()
    {
        MessageSend message = MessageNotMap(13);
        _enqueueMessage(message);
    }

    // Maybe unused
    virtual void AddFriend(const char *name)
    {
        MessageSend message(0x35); // 53
        message.WriteString(name);
        _enqueueMessage(message);
    }

    // Maybe unused
    virtual void AddPartyAccept(int32_t playerID)
    {
        MessageSend message(0x4C); // 76
        message.WriteInt32(playerID);
        _enqueueMessage(message);
    }

    // Maybe unused
    virtual void AddPartyCancel(int32_t playerID)
    {
        MessageSend message(0x4D); // 77
        message.WriteInt32(playerID);
        _enqueueMessage(message);
    }

    // Send or accept PvP request.
    // Actions:
    // 0 = send PvP request
    // 1 = accept PvP request
    // 2 = ???
    // Types:
    // 3 = challenge
    // 4 = practice
    virtual void PvP(uint8_t action, uint8_t type, int32_t playerId)
    {
        MessageSend message(0xC5); // -59
        message.WriteUInt8(action);
        message.WriteUInt8(type);
        message.WriteInt32(playerId);
        _enqueueMessage(message);
    }

    virtual void RequestMapTemplate(uint8_t mapTemplateId)
    {
        MessageSend message = MessageNotMap(10);
        message.WriteUInt8(mapTemplateId);
        _enqueueMessage(message);
    }

    // Send private chat message to the given player ID.
    virtual void ChatPlayer(const char *text, int32_t id)
    {
        MessageSend message(0xB8); // -72
        message.WriteInt32(id);
        message.WriteString(text);
        _enqueueMessage(message);
    }

    // Send global chat message to all players in the server.
    // Cost: 5 gems.
    virtual void ChatGlobal(const char *text)
    {
        MessageSend message(0xB9); // -71
        message.WriteString(text);
        _enqueueMessage(message);
    }

    // Top-up using card serial and pin.
    virtual void SendCardInfo(const char *serial, const char *pin)
    {
        MessageSend message = MessageNotMap(16);
        message.WriteString(serial);
        message.WriteString(pin);
        _enqueueMessage(message);
    }

    // Change character name.
    virtual void ChangeName(const char *name, int32_t id)
    {
        MessageSend message = MessageNotMap(18);
        message.WriteInt32(id);
        message.WriteString(name);
        _enqueueMessage(message);
    }

    virtual void RequestIcon(int32_t id)
    {
        MessageSend message(0xBD); // -67
        message.WriteInt32(id);
        _enqueueMessage(message);
    }

    // Maybe unused
    virtual void ActiveAccProtect(uint32_t password)
    {
        MessageSend message = MessageNotMap(37);
        message.WriteUInt32(password);
        _enqueueMessage(message);
    }

    // Clear account protection with the given password.
    virtual void ClearAccProtect(uint32_t password)
    {
        MessageSend message = MessageNotMap(41);
        message.WriteUInt32(password);
        _enqueueMessage(message);
    }

    // Maybe unused
    virtual void OpenLockAccProtect(uint32_t password)
    {
        MessageSend message = MessageNotMap(39);
        message.WriteUInt32(password);
        _enqueueMessage(message);
    }

    virtual void GetBgTemplate(int16_t id)
    {
        MessageSend message(0xE0); // -32
        message.WriteInt16(id);
        _enqueueMessage(message);
    }

    virtual void GetMapOffline()
    {
        MessageSend message(0xDF); // -33
        _enqueueMessage(message);
    }

    // Acknowledge that the update has been completed.
    virtual void FinishUpdate()
    {
        MessageSend message(0xDA); // -38
        _enqueueMessage(message);
    }

    virtual void FinishUpdate(int32_t playerID)
    {
        MessageSend message(0xDA); // -38
        message.WriteInt32(playerID);
        _enqueueMessage(message);
    }

    // Acknowledge that the map has been loaded.
    virtual void FinishLoadMap()
    {
        MessageSend message(0xD9); // -39
        _enqueueMessage(message);
    }

    virtual void RequestBagImage(int16_t ID)
    {
        MessageSend message(0xC1); // -63
        message.WriteInt16(ID);
        _enqueueMessage(message);
    }

    // Create a new game character.
    virtual void NewGame()
    {
        MessageSend message(0x9B); // -101
        message.WriteUInt16(0);
        message.WriteUInt8(1);
        _enqueueMessage(message);
    }

    // Update the number of senzu beans on the tree.
    virtual void GetMagicTree(uint8_t action = 2)
    {
        MessageSend message(0xDE); // -34
        message.WriteUInt8(action);
        _enqueueMessage(message);
    }

    // Level up the current player's base points.
    // The number of points to increase must be 1, 10 or 100.
    // Types:
    // 0 = Base HP
    // 1 = Base MP
    // 2 = Base attack
    // 3 = Base defense
    // 4 = Base critical
    virtual void UpPotential(uint8_t type, uint16_t points)
    {
        MessageSend message = MessageSubCommand(16);
        message.WriteUInt8(type);
        message.WriteUInt16(points);
        _enqueueMessage(message);
    }

    // Request resource update from the server.
    // Actions:
    // 1 = request resource
    // 2 = acknowledge resource received
    // 3 = finish resource update
    virtual void GetResource(uint8_t action)
    {
        MessageSend message(0xB6); // -74
        message.WriteUInt8(action);
        _enqueueMessage(message);
    }

    // Go to the selected map using the spaceship.
    // The current player must have the "10 Capsules pack" or
    // "Special Capsule" item in the inventory in order to
    // use the spaceship to quickly travel to other maps.
    // selected: index of the selected map in the spaceship menu.
    virtual void RequestMapSelect(uint8_t selected)
    {
        MessageSend message(0xA5); // -91
        message.WriteUInt8(selected);
        _enqueueMessage(message);
    }

    // Request pet information.
    virtual void PetInfo()
    {
        MessageSend message(0x95); // -107
        _enqueueMessage(message);
    }

    // Send challenge request to the selected player in the "topName" leaderboard.
    // selected: index of the selected player in the leaderboard.
    virtual void SendTop(const char *topName, uint8_t selected)
    {
        MessageSend message(0xA0); // -96
        message.WriteString(topName);
        message.WriteUInt8(selected);
        _enqueueMessage(message);
    }

    // Manage enemy list.
    // Actions:
    // 0 = Request enemy list information.
    // 1 = teleport to the enemy's location and take revenge. Cost: 1 gem.
    // 2 = remove enemy from the list.
    virtual void Enemy(uint8_t action, int32_t playerID = -1)
    {
        MessageSend message(0x9D); // -99
        message.WriteUInt8(action);
        message.WriteInt32(playerID);
        _enqueueMessage(message);
    }

    // Manage consigned items.
    // Actions:
    // 0 = consign item (requires itemID, moneyType, cost, quantity)
    // 1 = cancel item consignment (requires itemID)
    // 2 = receive money from sold item (requires itemID)
    // 3 = buy consigned item (requires itemID, moneyType, cost)
    // 4 = load consigned items list (requires moneyType, cost becomes page number)
    // 5 = bump the consigned item to the top of the list (requires itemID)
    // Money types:
    // 0 = gold
    // 1 = gem
    virtual void Consign(uint8_t action, int16_t itemID = -1, int8_t moneyType = -1, int32_t cost = -1, int32_t quantity = -1)
    {
        MessageSend message(0x9C); // -100
        message.WriteUInt8(action);
        if (action == 0)
        {
            message.WriteInt16(itemID);
            message.WriteInt8(moneyType);
            message.WriteInt32(cost);
            message.WriteInt32(quantity);
        }
        else if (action == 1 || action == 2)
            message.WriteInt16(itemID);
        else if (action == 3)
        {
            message.WriteInt16(itemID);
            message.WriteInt8(moneyType);
            message.WriteInt32(cost);
        }
        else if (action == 4)
        {
            message.WriteInt8(moneyType);
            message.WriteInt8(static_cast<int8_t>(cost));
        }
        if (action == 5)
            message.WriteInt16(itemID);
        _enqueueMessage(message);
    }

    // Actions:
    // 0 = request flag information
    // 1 = set flag
    // 2 = request flag image
    // Flag types:
    // 0 = remove flag
    // 1 = cyan flag
    // 2 = red flag
    // 3 = violet flag
    // 4 = yellow flag
    // 5 = green flag
    // 6 = pink flag
    // 7 = orange flag
    // 8 = grey flag
    // 9 = Kaio flag
    // 10 = Mabu flag
    // 11 = blue flag
    // 12 = white flag
    // 13 = black flag
    virtual void GetFlag(uint8_t action, int8_t flagType = -1)
    {
        MessageSend message(0x99); // -103
        message.WriteUInt8(action);
        if (action != 0)
            message.WriteInt8(flagType);
        _enqueueMessage(message);
    }

    // Lock the inventory with the given password.
    // Password is a 6-digit number.
    virtual void SetLockInventory(uint32_t password)
    {
        MessageSend message(0x98); // -104
        message.WriteUInt32(password);
        _enqueueMessage(message);
    }

    // Update disciple/pet status.
    // Status:
    // 0 = follow
    // 1 = protect
    // 2 = attack
    // 3 = go home
    // 4 = fusion
    // 5 = permanently fuse (only for Namekian)
    virtual void PetStatus(uint8_t status)
    {
        MessageSend message(0x94); // -108
        message.WriteUInt8(status);
        _enqueueMessage(message);
    }

    // Accelerate spaceship to Future. Cost: 1 gem per use.
    virtual void TransportNow()
    {
        MessageSend message(0x97); // -105
        _enqueueMessage(message);
    }

    virtual void Funsion(uint8_t type)
    {
        // type: 4, 5
        // check the Char::setFusion method.
        MessageSend message(0x7D); // 125
        message.WriteUInt8(type);
        _enqueueMessage(message);
    }

    virtual void ImageSource()
    {
        MessageSend message(0x91); // -111
        message.WriteUInt16(0);
        _enqueueMessage(message);
    }

    virtual void SendServerData(uint8_t action, int32_t id, const std::optional<std::vector<uint8_t>> &data = std::nullopt)
    {
        MessageSend message(0x92); // -110
        message.WriteUInt8(action);
        if (action == 1)
        {
            message.WriteInt32(id);
            if (data.has_value())
            {
                message.WriteInt16(static_cast<int16_t>(data->size()));
                message.WriteRawBytes(data.value());
            }
        }
        _enqueueMessage(message);
    }

    // Change skill shortcut displayed on the game screen.
    virtual void ChangeOnKeyScr(const std::vector<int8_t> &skillTemplateIDs)
    {
        MessageSend message(0x8F); // -113
        for (int8_t sk : skillTemplateIDs)
            message.WriteInt8(sk);
        _enqueueMessage(message);
    }

    // Harvest senzu beans from the tree.
    // Only applicable when the current player is using the "Auto play" item.
    virtual void RequestBean()
    {
        MessageSend message(0x8E); // -114
        _enqueueMessage(message);
    }

    // Send challenge request to the player in the top players leaderboard.
    virtual void SendChallenge(int32_t topPid)
    {
        MessageSend message(0x8A); // -118
        message.WriteInt32(topPid);
        _enqueueMessage(message);
    }

    // Open player menu for the given player ID.
    virtual void MessagePlayerMenu(int32_t playerID)
    {
        MessageSend message(0xE2); // -30
        message.WriteInt8(63);
        message.WriteInt32(playerID);
        _enqueueMessage(message);
    }

    // Perform action in the player menu for the given player ID.
    // select: index of the selected action in the player menu.
    virtual void PlayerMenuAction(int32_t playerID, uint16_t select)
    {
        MessageSend message(0xE2); // -30
        message.WriteInt8(64);
        message.WriteInt32(playerID);
        message.WriteUInt16(select);
        _enqueueMessage(message);
    }

    virtual void GetImgByName(const char *nameImg)
    {
        MessageSend message(0x42); // 66
        message.WriteString(nameImg);
        _enqueueMessage(message);
    }

    virtual void SendCrackBall(uint8_t type, uint8_t quantity)
    {
        MessageSend message(0x81); // -127
        message.WriteUInt8(type);
        message.WriteUInt8(quantity);
        _enqueueMessage(message);
    }

    virtual void SendRada(int8_t i, int16_t id)
    {
        MessageSend message(0x7F); // 127
        message.WriteInt8(i);
        message.WriteInt16(id);
        _enqueueMessage(message);
    }

    // Request account deletion.
    virtual void SendDelAcc()
    {
        MessageSend message(0x45); // 69
        _enqueueMessage(message);
    }

    // Use currently selected skill without a target.
    // The current skill must be a "9th skill"
    // (the new special skills: Mafuba, Renzoku Energy Dan,
    // and Super Kamekameha).
    // cdir: the current direction of the player (-1 = left, 1 = right).
    virtual void NewSkillNotFocus(uint8_t idTemplateSkill, int8_t cdir, int16_t targetX, int16_t targetY, int16_t cx, int16_t cy)
    {
        MessageSend message(0xD3); // -45
        message.WriteInt8(20);
        message.WriteUInt8(idTemplateSkill);
        message.WriteInt16(cx);
        message.WriteInt16(cy);
        message.WriteInt8(cdir);
        message.WriteInt16(targetX);
        message.WriteInt16(targetY);
        _enqueueMessage(message);
    }

    virtual void SendCTReady(int8_t sub, int8_t subSub)
    {
        MessageSend message(0x18); // 24
        message.WriteInt8(sub);
        message.WriteInt8(subSub);
        _enqueueMessage(message);
    }

protected:
    MessageSend MessageNotMap(uint8_t command)
    {
        MessageSend message(0xE4); // -28
        message.WriteUInt8(command);
        return message;
    }

    MessageSend MessageNotLogin(uint8_t command)
    {
        MessageSend message(0xE3); // -29
        message.WriteUInt8(command);
        return message;
    }

    MessageSend MessageSubCommand(uint8_t command)
    {
        MessageSend message(0xE2); // -30
        message.WriteUInt8(command);
        return message;
    }

    inline static constexpr uint8_t INFO[] = {
        0x52, 0x61, 0x72, 0x21, 0x1A, 0x07, 0x00, 0xCF,
        0x90, 0x73, 0x00, 0x00, 0x0D, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0xBA, 0xA4, 0x74, 0x24,
        0x94, 0x37, 0x00, 0x30, 0x00, 0x00, 0x00, 0x20,
        0x00, 0x00, 0x00, 0x02, 0x9C, 0xE4, 0x20, 0x0F,
        0xEA, 0x59, 0x2B, 0x57, 0x1D, 0x33, 0x0A, 0x00,
        0x20, 0x00, 0x00, 0x00, 0x69, 0x6E, 0x66, 0x6F,
        0x5F, 0x34, 0x2E, 0x74, 0x78, 0x74, 0xA5, 0xEA,
        0x17, 0xF7, 0x23, 0x4E, 0x09, 0xCD, 0x00, 0xF0,
        0x4F, 0x4B, 0x45, 0x5B, 0x7F, 0xB7, 0xC8, 0xC2,
        0x15, 0x34, 0xE0, 0x6E, 0x28, 0xE1, 0x4E, 0x5B,
        0xFF, 0xB0, 0x8D, 0x5B, 0xD1, 0xFB, 0xE5, 0xDE,
        0xFE, 0xC9, 0xD3, 0xF6, 0xD3, 0x27, 0xAF, 0xE6,
        0x7C, 0xC2, 0xD4, 0xD5, 0xA7, 0x27, 0x6D, 0xB8,
        0x0A, 0x60, 0xC9, 0x1D, 0xFD, 0xF5, 0x41, 0xB1,
        0x80, 0x38, 0xBB, 0xC4, 0x3D, 0x7B, 0x00, 0x40,
        0x07, 0x00
    };
};
