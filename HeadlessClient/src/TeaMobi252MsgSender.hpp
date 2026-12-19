#pragma once

#include "TeaMobiMsgSender.hpp"

#define TEAMOBI252_PLATFORM "Pc platform xxx"
#define TEAMOBI252_VERSION "2.5.2"
#define TEAMOBI252_LOGIN_CODES_GENERATED "61e2cfd5fa242a1c3c4349b7204c6c47"

class TeaMobi252MsgSender : public TeaMobiMsgSender
{
public:
    TeaMobi252MsgSender() : TeaMobiMsgSender() {}
    explicit TeaMobi252MsgSender(GameSession &session) : TeaMobiMsgSender(session) {}

    using TeaMobiMsgSender::Login;

    const char *ClientPlatform() const override { return TEAMOBI252_PLATFORM; }
    const char *ClientVersion() const override { return TEAMOBI252_VERSION; }

    void Login(const char *username, const char *password, bool registered) override
    {
        MessageSend message = MessageNotLogin(0);
        message.WriteString(TEAMOBI252_LOGIN_CODES_GENERATED);
        message.WriteString(username);
        message.WriteString(password);
        message.WriteString(ClientVersion());
        message.WriteBool(!registered);
        _enqueueMessage(message);
    }

    void CharMove(int16_t cx, int16_t cy, uint8_t type) { Move(cx, cy, type); }
    void CharMove(int16_t cx, uint8_t type) { Move(cx, type); }
};
