#pragma once

#include <functional>
#include <string>

class GameEvents
{
public:
    std::function<void(const std::string &)> IPAddressListReceived;
    std::function<void(const std::string &)> DialogMessageReceived;
    std::function<void(const std::string &)> ServerMessageReceived;
    std::function<void(const std::string &)> ServerAlertReceived;
    std::function<void(const std::string &)> GameNotificationReceived;
    std::function<void(const std::string &, const std::string &)> ServerChatReceived;
    std::function<void(const std::string &, const std::string &)> PrivateChatReceived;
    std::function<void(const std::string &)> ServerNotificationReceived;
    std::function<void(const std::string &)> UnknownMessageReceived;

    void OnIPAddressListReceived(const std::string &ipList) const
    {
        if (IPAddressListReceived)
            IPAddressListReceived(ipList);
    }

    void OnDialogMessageReceived(const std::string &message) const
    {
        if (DialogMessageReceived)
            DialogMessageReceived(message);
    }

    void OnServerMessageReceived(const std::string &message) const
    {
        if (ServerMessageReceived)
            ServerMessageReceived(message);
    }

    void OnServerAlertReceived(const std::string &alert) const
    {
        if (ServerAlertReceived)
            ServerAlertReceived(alert);
    }

    void OnGameNotificationReceived(const std::string &notification) const
    {
        if (GameNotificationReceived)
            GameNotificationReceived(notification);
    }

    void OnServerChatReceived(const std::string &sender, const std::string &message) const
    {
        if (ServerChatReceived)
            ServerChatReceived(sender, message);
    }

    void OnPrivateChatReceived(const std::string &sender, const std::string &message) const
    {
        if (PrivateChatReceived)
            PrivateChatReceived(sender, message);
    }

    void OnServerNotificationReceived(const std::string &notification) const
    {
        if (ServerNotificationReceived)
            ServerNotificationReceived(notification);
    }

    void OnUnknownMessageReceived(const std::string &message) const
    {
        if (UnknownMessageReceived)
            UnknownMessageReceived(message);
    }
};
