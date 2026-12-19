#pragma once

#include "TeaMobiMsgSender.hpp"

#define TEAMOBI247_PLATFORM "Pc platform xxx"
#define TEAMOBI247_VERSION "2.4.7"

class TeaMobi247MsgSender : public TeaMobiMsgSender
{
public:
    TeaMobi247MsgSender() : TeaMobiMsgSender() {}
    explicit TeaMobi247MsgSender(GameSession &session) : TeaMobiMsgSender(session) {}

    const char *ClientPlatform() const override { return TEAMOBI247_PLATFORM; }
    const char *ClientVersion() const override { return TEAMOBI247_VERSION; }

    void CharMove(int16_t cx, int16_t cy, uint8_t type) { Move(cx, cy, type); }
    void CharMove(int16_t cx, uint8_t type) { Move(cx, type); }
};
