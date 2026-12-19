#pragma once

#include "TeaMobiMsgReceiver.hpp"

class TeaMobi252MsgReceiver : public TeaMobiMsgReceiver
{
public:
    TeaMobi252MsgReceiver() : TeaMobiMsgReceiver() {}
    explicit TeaMobi252MsgReceiver(GameSession &session) : TeaMobiMsgReceiver(session) {}
};
