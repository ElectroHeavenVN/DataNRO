#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <condition_variable>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unistd.h>
#include <unordered_set>
#include <vector>

#include "default_config.h"
#include "FileWriter.hpp"
#include "GameData.hpp"
#include "GameSession.hpp"
#include "JsonStream.hpp"
#include "Logger.hpp"
#include "TeaMobi252MsgReceiver.hpp"
#include "TeaMobi252MsgSender.hpp"
#include "TeaMobiGameSession.hpp"
#include "TeaMobiMsgSender.hpp"
#include "Utils.hpp"
#include "json.hpp"

using namespace std;
namespace fs = filesystem;

namespace
{
    struct SessionConfig
    {
        string type;
        string host;
        uint16_t port = 0;
        string unregisteredUser;
        string account;
        string password;
        bool downloadSharedAssets = false;
        string folderName;
    };

    struct SharedIconPlan
    {
        mutex mtx;
        bool fromAssetSession = false;
        bool hasData = false;
        int maxSmall = 0;
        vector<int> referencedIds;
    };

    bool IsVietnameseServer(const SessionConfig &cfg)
    {
        return cfg.folderName.rfind("Server", 0) == 0 ||
               cfg.folderName.rfind("Super", 0) == 0;
    }

    constexpr size_t ICON_BATCH_SIZE = 90;

    struct AppConfig
    {
        int maxRunSeconds = MAX_RUN_SECONDS;
        vector<int> overwriteIconIDs;
        vector<SessionConfig> sessions;
    };

    struct SessionContext
    {
        SessionConfig cfg;
        string tag;
        GameSession session;
        bool loggedIn = false;
        bool saveIconFailed = false;
        uint64_t lastChangeZoneMs = 0;
        uint64_t nextChangeZoneIntervalMs = 1000;
    };

    string Trim(const string &s)
    {
        size_t start = 0;
        while (start < s.size() && isspace(static_cast<unsigned char>(s[start])))
            ++start;
        size_t end = s.size();
        while (end > start && isspace(static_cast<unsigned char>(s[end - 1])))
            --end;
        return s.substr(start, end - start);
    }

    string ToLower(string s)
    {
        for (char &c : s)
            c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        return s;
    }

    vector<string> SplitKeepEmpty(const string &s, char delim)
    {
        vector<string> out;
        size_t start = 0;
        while (true)
        {
            size_t pos = s.find(delim, start);
            if (pos == string::npos)
            {
                out.push_back(s.substr(start));
                break;
            }
            out.push_back(s.substr(start, pos - start));
            start = pos + 1;
        }
        return out;
    }

    bool ParseBool(const string &val, bool &out)
    {
        string lower = ToLower(Trim(val));
        if (lower == "true" || lower == "1")
        {
            out = true;
            return true;
        }
        if (lower == "false" || lower == "0")
        {
            out = false;
            return true;
        }
        return false;
    }

    bool ParseDataLine(const string &rawLine, SessionConfig &out, string &err)
    {
        string line = rawLine;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        line = Trim(line);
        if (line.empty())
            return false;
        vector<string> arr = SplitKeepEmpty(line, '|');
        if (arr.size() < 8)
        {
            err =   "Expected 8 '|'-separated fields: "
                    "type|host|port|unregisteredUser|account|password|downloadSharedAssets|folderName";
            return false;
        }
        out.type = Trim(arr[0]);
        out.host = Trim(arr[1]);
        string portStr = Trim(arr[2]);
        out.unregisteredUser = Trim(arr[3]);
        out.account = Trim(arr[4]);
        out.password = arr[5];
        if (!out.password.empty() && out.password.back() == '\r')
            out.password.pop_back();
        try
        {
            unsigned long p = stoul(portStr);
            if (p == 0 || p > 65535)
            {
                err = "Port out of range: " + portStr;
                return false;
            }
            out.port = static_cast<uint16_t>(p);
        }
        catch (...)
        {
            err = "Invalid port: " + portStr;
            return false;
        }
        if (!ParseBool(arr[6], out.downloadSharedAssets))
        {
            err = "Invalid boolean for downloadSharedAssets: " + arr[6];
            return false;
        }
        out.folderName = Trim(arr[7]);
        if (out.type.empty() || out.host.empty() || out.folderName.empty())
        {
            err = "type, host, and folderName must not be empty";
            return false;
        }
        return true;
    }

    struct CliOptions
    {
        bool showHelp = false;
        bool hasConfigPath = false;
        fs::path configPath;
        bool hasMaxRunSeconds = false;
        int maxRunSeconds = 0;
        bool hasOverwriteIcons = false;
        vector<int> overwriteIconIDs;
        int iconPart = 0;   // 1-based (0 = disabled/all)
        int iconParts = 1;  // total parts
        bool iconsOnly = false;
    };

    bool ParseOverwriteIconsString(const string &s, vector<int> &out)
    {
        out.clear();
        string trimmed = Trim(s);
        if (trimmed.empty())
            return true;
        for (const string &tok : SplitKeepEmpty(trimmed, ','))
        {
            string t = Trim(tok);
            if (!t.empty())
                out.push_back(stoi(t));
        }
        return true;
    }

    bool ParseOverwriteIcons(const nlohmann::json &j, vector<int> &out)
    {
        if (!j.contains("OVERWRITE_ICONS"))
            return true;
        const auto &v = j.at("OVERWRITE_ICONS");
        if (v.is_null())
            return true;
        if (v.is_array())
        {
            out.clear();
            for (const auto &item : v)
            {
                if (item.is_number_integer())
                    out.push_back(item.get<int>());
                else if (item.is_string())
                {
                    string s = Trim(item.get<string>());
                    if (!s.empty())
                        out.push_back(stoi(s));
                }
            }
            return true;
        }
        if (v.is_string())
            return ParseOverwriteIconsString(v.get<string>(), out);
        return false;
    }

    bool LoadConfig(const fs::path &configPath, AppConfig &config)
    {
        ifstream ifs(configPath);
        if (!ifs)
        {
            Logger::printf("Failed to open config file: %s\n", configPath.string().c_str());
            return false;
        }
        nlohmann::json j;
        try
        {
            ifs >> j;
        }
        catch (const exception &ex)
        {
            Logger::printf("Failed to parse JSON config %s: %s\n", configPath.string().c_str(), ex.what());
            return false;
        }
        if (!j.is_object())
        {
            Logger::printf("Config root must be a JSON object.\n");
            return false;
        }
        if (j.contains("MAX_RUN_SECONDS") && !j.at("MAX_RUN_SECONDS").is_null())
        {
            const auto &v = j.at("MAX_RUN_SECONDS");
            if (v.is_number_integer())
                config.maxRunSeconds = v.get<int>();
            else if (v.is_string())
                config.maxRunSeconds = stoi(Trim(v.get<string>()));
        }
        try
        {
            if (!ParseOverwriteIcons(j, config.overwriteIconIDs))
            {
                Logger::printf("Invalid OVERWRITE_ICONS format in config.\n");
                return false;
            }
        }
        catch (const exception &ex)
        {
            Logger::printf("Failed to parse OVERWRITE_ICONS: %s\n", ex.what());
            return false;
        }
        if (!j.contains("DATA") || j.at("DATA").is_null())
        {
            Logger::printf("DATA is missing in config file!\n");
            return false;
        }
        vector<string> rawLines;
        const auto &dataVal = j.at("DATA");
        if (dataVal.is_string())
        {
            for (const string &l : SplitKeepEmpty(dataVal.get<string>(), '\n'))
                rawLines.push_back(l);
        }
        else if (dataVal.is_array())
        {
            for (const auto &elem : dataVal)
            {
                if (!elem.is_string())
                {
                    Logger::printf("Each item in DATA array must be a string.\n");
                    return false;
                }
                for (const string &l : SplitKeepEmpty(elem.get<string>(), '\n'))
                    rawLines.push_back(l);
            }
        }
        else
        {
            Logger::printf("DATA must be a multi-line string or an array of strings.\n");
            return false;
        }
        for (size_t i = 0; i < rawLines.size(); ++i)
        {
            if (Trim(rawLines[i]).empty())
                continue;
            SessionConfig sc;
            string err;
            if (!ParseDataLine(rawLines[i], sc, err))
            {
                Logger::printf("Invalid DATA line %zu: %s\n", i + 1, err.c_str());
                return false;
            }
            config.sessions.push_back(std::move(sc));
        }
        if (config.sessions.empty())
        {
            Logger::printf("No valid session entries found in DATA!\n");
            return false;
        }
        return true;
    }

    fs::path GetExecutableDir(const char *argv0)
    {
        char buf[4096];
        ssize_t len = ::readlink("/proc/self/exe", buf, sizeof(buf) - 1);
        if (len > 0)
        {
            buf[len] = '\0';
            return fs::path(buf).parent_path();
        }
        if (argv0 && argv0[0] != '\0')
        {
            error_code ec;
            fs::path p = fs::weakly_canonical(fs::path(argv0), ec);
            if (!ec && !p.empty())
                return p.parent_path();
            fs::path parent = fs::path(argv0).parent_path();
            if (!parent.empty())
                return parent;
        }
        error_code ec;
        return fs::current_path(ec);
    }

    void PrintUsage(const char *progName)
    {
        Logger::printf(
            "Usage: %s [config_path] [options]\n"
            "Options:\n"
            "  -c, --config <path>            Path to JSON config file (default: <exe_dir>/%s)\n"
            "  -m, --max-run-seconds <sec>    Override MAX_RUN_SECONDS from config\n"
            "  -o, --overwrite-icons <ids>    Override OVERWRITE_ICONS (e.g. \"-1\", \"1,2,3\", or \"\")\n"
            "      --icon-part <1..N>         Download only icons with (id %% N) == (part - 1)\n"
            "      --icon-parts <N>           Total number of icon parts (default: 1)\n"
            "      --icons-only               Skip JSON/Resources/Map/Mob downloads; fetch icons only\n"
            "  -h, --help                     Show this help message\n",
            progName ? progName : "datanro",
            DEFAULT_CONFIG_PATH);
    }

    bool ParseCliOptions(int argc, char *argv[], CliOptions &opts)
    {
        auto readFlagValue = [&](int &i, const string &arg, const char *name, string &val) -> bool
        {
            size_t eq = arg.find('=');
            if (eq != string::npos)
            {
                val = arg.substr(eq + 1);
                return true;
            }
            if (i + 1 >= argc)
            {
                Logger::printf("Missing value for option %s\n", name);
                return false;
            }
            val = argv[++i];
            return true;
        };
        auto matchFlag = [](const string &arg, const char *longName, const char *shortName, const char *altName = nullptr) -> bool
        {
            string key = arg;
            size_t eq = key.find('=');
            if (eq != string::npos)
                key = key.substr(0, eq);
            if (longName && key == longName)
                return true;
            if (shortName && eq == string::npos && key == shortName)
                return true;
            if (altName && key == altName)
                return true;
            return false;
        };
        for (int i = 1; i < argc; ++i)
        {
            string arg = argv[i];
            if (arg == "-h" || arg == "--help")
            {
                opts.showHelp = true;
                return true;
            }
            if (matchFlag(arg, "--config", "-c"))
            {
                string val;
                if (!readFlagValue(i, arg, "--config", val))
                    return false;
                opts.configPath = fs::path(val);
                opts.hasConfigPath = true;
                continue;
            }
            if (matchFlag(arg, "--max-run-seconds", "-m", "--MAX_RUN_SECONDS"))
            {
                string val;
                if (!readFlagValue(i, arg, "--max-run-seconds", val))
                    return false;
                try
                {
                    opts.maxRunSeconds = stoi(Trim(val));
                    opts.hasMaxRunSeconds = true;
                }
                catch (...)
                {
                    Logger::printf("Invalid integer for --max-run-seconds: %s\n", val.c_str());
                    return false;
                }
                continue;
            }
            if (arg == "--icons-only")
            {
                opts.iconsOnly = true;
                continue;
            }
            if (matchFlag(arg, "--icon-part", nullptr))
            {
                string val;
                if (!readFlagValue(i, arg, "--icon-part", val))
                    return false;
                try
                {
                    opts.iconPart = stoi(Trim(val));
                }
                catch (...)
                {
                    Logger::printf("Invalid integer for --icon-part: %s\n", val.c_str());
                    return false;
                }
                continue;
            }
            if (matchFlag(arg, "--icon-parts", nullptr))
            {
                string val;
                if (!readFlagValue(i, arg, "--icon-parts", val))
                    return false;
                try
                {
                    opts.iconParts = stoi(Trim(val));
                }
                catch (...)
                {
                    Logger::printf("Invalid integer for --icon-parts: %s\n", val.c_str());
                    return false;
                }
                continue;
            }
            if (matchFlag(arg, "--overwrite-icons", "-o", "--OVERWRITE_ICONS"))
            {
                string val;
                if (!readFlagValue(i, arg, "--overwrite-icons", val))
                    return false;
                try
                {
                    ParseOverwriteIconsString(val, opts.overwriteIconIDs);
                    opts.hasOverwriteIcons = true;
                }
                catch (...)
                {
                    Logger::printf("Invalid integer list for --overwrite-icons: %s\n", val.c_str());
                    return false;
                }
                continue;
            }
            if (!arg.empty() && arg[0] != '-' && !opts.hasConfigPath)
            {
                opts.configPath = fs::path(arg);
                opts.hasConfigPath = true;
                continue;
            }
            Logger::printf("Unknown option: %s\n", arg.c_str());
            return false;
        }
        if (!opts.hasConfigPath)
            opts.configPath = GetExecutableDir(argc > 0 ? argv[0] : nullptr) / DEFAULT_CONFIG_PATH;
        return true;
    }

    bool CreateSessionForType(const SessionConfig &cfg, GameSession &outSession)
    {
        if (cfg.type == "TeaMobi")
        {
            Logger::printf("[%s] Creating TeaMobi session (%s:%u)...\n", cfg.folderName.c_str(), cfg.host.c_str(), cfg.port);
            outSession = CreateTeaMobiGameSession(cfg.host, cfg.port);
            return true;
        }
        Logger::printf("[%s] Unknown message handler type \"%s\"!\n", cfg.folderName.c_str(), cfg.type.c_str());
        return false;
    }

    void PumpMs(SessionContext &ctx, uint64_t durationMs, const function<bool()> &earlyStop = nullptr, bool changeZone = false)
    {
        uint64_t start = Utils::Millis();
        if (changeZone && ctx.lastChangeZoneMs == 0)
        {
            ctx.lastChangeZoneMs = start;
            ctx.nextChangeZoneIntervalMs = static_cast<uint64_t>(30000 + Utils::RandomInt(-5000, 5001));
        }
        while (true)
        {
            if (earlyStop && earlyStop())
                break;
            uint64_t now = Utils::Millis();
            if (now - start >= durationMs)
                break;
            if (!ctx.session.IsConnected())
            {
                uint64_t remaining = durationMs - (now - start);
                Utils::SleepMs(static_cast<uint32_t>(remaining < 50 ? remaining : 50));
                continue;
            }
            if (changeZone && (now - ctx.lastChangeZoneMs >= ctx.nextChangeZoneIntervalMs))
            {
                uint8_t zoneId = static_cast<uint8_t>(Utils::RandomInt(0, 3));
                auto &sender = static_cast<TeaMobiMsgSender &>(ctx.session.Sender());
                sender.RequestChangeZone(zoneId);
                Logger::printf("%s Changing zone to %u...\n", ctx.tag.c_str(), zoneId);
                ctx.lastChangeZoneMs = now;
                ctx.nextChangeZoneIntervalMs = static_cast<uint64_t>(30000 + Utils::RandomInt(-5000, 5001));
            }
            ctx.session.Update();
            if (!ctx.session.IsConnected())
                continue;
            uint64_t afterUpdate = Utils::Millis();
            if (afterUpdate - start >= durationMs)
                break;
            uint64_t remaining = durationMs - (afterUpdate - start);
            int waitMs = static_cast<int>(remaining < 20 ? remaining : 20);
            ctx.session.WaitForData(waitMs);
        }
    }

    void RegisterEventListeners(SessionContext &ctx)
    {
        GameEvents &events = ctx.session.Receiver().EventListeners();
        const string tag = ctx.tag;
        events.IPAddressListReceived = [tag](const string &msg)
        {
            (void)tag;
            (void)msg;
            //Logger::printf("%s IP address list received:\n%s\n", tag.c_str(), msg.c_str());
        };
        events.DialogMessageReceived = [tag](const string &msg)
        {
            Logger::printf("%s Dialog message received:\n%s\n", tag.c_str(), msg.c_str());
        };
        events.ServerMessageReceived = [tag](const string &msg)
        {
            Logger::printf("%s Server message received:\n%s\n", tag.c_str(), msg.c_str());
        };
        events.ServerAlertReceived = [tag](const string &msg)
        {
            Logger::printf("%s Server alert received:\n%s\n", tag.c_str(), msg.c_str());
        };
        events.ServerChatReceived = [tag](const string &name, const string &msg)
        {
            (void)tag;
            (void)name;
            (void)msg;
            //Logger::printf("%s Server chat received from %s:\n%s\n", tag.c_str(), name.c_str(), msg.c_str());
        };
        events.PrivateChatReceived = [tag](const string &name, const string &msg)
        {
            (void)tag;
            (void)name;
            (void)msg;
            //Logger::printf("%s Private chat received from %s:\n%s\n", tag.c_str(), name.c_str(), msg.c_str());
        };
        events.ServerNotificationReceived = [tag](const string &msg)
        {
            if (msg.find("180 phút") == string::npos &&
                msg.find("180 minute") == string::npos &&
                msg.find("180 menit") == string::npos)
                return;
            Logger::printf("%s Server notification received:\n%s\n", tag.c_str(), msg.c_str());
        };
        events.UnknownMessageReceived = [tag](const string &msg)
        {
            Logger::printf("%s Unknown message received:\n%s\n", tag.c_str(), msg.c_str());
        };
        events.GameNotificationReceived = [&ctx](const string &msg)
        {
            Logger::printf("%s Game notification received:\n%s\n", ctx.tag.c_str(), msg.c_str());
            if (
                msg.rfind("Nhiệm vụ của bạn là", 0) == 0 ||
                msg.rfind("Your mission is", 0) == 0 ||
                msg.rfind("Misimu adalah", 0) == 0
            )
                ctx.loggedIn = true;
        };
    }

    bool ConnectWithRetries(SessionContext &ctx)
    {
        const string &host = ctx.cfg.host;
        uint16_t port = ctx.cfg.port;
        Logger::printf("%s Connecting to %s:%u...\n", ctx.tag.c_str(), host.c_str(), port);
        int retry = 0;
        for (; retry < 5; ++retry)
        {
            if (ctx.session.Connect(host, port, 15000))
                break;
            Logger::printf("%s Failed to connect to %s:%u (attempt %d/5)!\n", ctx.tag.c_str(), host.c_str(), port, retry + 1);
        }
        if (retry == 5)
        {
            Logger::printf("%s Failed to connect to %s:%u after 5 attempts!\n", ctx.tag.c_str(), host.c_str(), port);
            return false;
        }
        PumpMs(ctx, 10000, [&]() { return ctx.session.HasEncKey() || !ctx.session.IsConnected(); });
        if (!ctx.session.IsConnected() || !ctx.session.HasEncKey())
        {
            Logger::printf("%s Failed to receive encryption key from %s:%u!\n", ctx.tag.c_str(), host.c_str(), port);
            ctx.session.Disconnect();
            return false;
        }
        Logger::printf("%s Connected successfully!\n", ctx.tag.c_str());
        return true;
    }

    bool LoginWithRetries(SessionContext &ctx)
    {
        auto &sender = static_cast<TeaMobiMsgSender &>(ctx.session.Sender());
        const string &unregisteredUser = ctx.cfg.unregisteredUser;
        const string &account = ctx.cfg.account;
        const string &password = ctx.cfg.password;
        for (int retryLogin = 0; retryLogin < 3; ++retryLogin)
        {
            if (!ctx.session.IsConnected())
                return false;
            ctx.loggedIn = false;
            if (!unregisteredUser.empty())
            {
                string masked = unregisteredUser.size() > 4 ? 
                    unregisteredUser.substr(0, 4) + string(unregisteredUser.size() - 4, '*') : 
                    string(unregisteredUser.size(), '*');
                Logger::printf("%s Login as %s\n", ctx.tag.c_str(), masked.c_str());
                sender.Login(unregisteredUser, "a", false);
            }
            else
            {
                Logger::printf("%s Login as %s\n", ctx.tag.c_str(), string(account.size(), '*').c_str());
                sender.Login(account, password, true);
            }
            PumpMs(ctx, 1000);
            sender.UpdateMap();
            sender.UpdateSkill();
            sender.UpdateItem();
            sender.UpdateData();
            PumpMs(ctx, 1000);
            sender.ClientOk();
            sender.FinishUpdate();
            PumpMs(ctx, 4000);
            sender.FinishLoadMap();
            PumpMs(ctx, 5000);
            PumpMs(ctx, 20000, [&]() { return ctx.loggedIn || !ctx.session.IsConnected(); });
            if (!ctx.loggedIn)
            {
                if (retryLogin == 2)
                {
                    Logger::printf("%s Login failed after 3 attempts!\n", ctx.tag.c_str());
                    return false;
                }
                Logger::printf("%s Login failed, retrying... (attempt %d/3)\n", ctx.tag.c_str(), retryLogin + 1);
                continue;
            }
            Logger::printf("%s Login successful!\n", ctx.tag.c_str());
            PumpMs(ctx, 2000);
            return true;
        }
        Logger::printf("%s Login failed after 3 attempts!\n", ctx.tag.c_str());
        return false;
    }

    size_t CountFilesInDir(const fs::path &dir)
    {
        error_code ec;
        if (!fs::exists(dir, ec))
            return 0;
        size_t count = 0;
        for (const auto &entry : fs::directory_iterator(dir, ec))
        {
            if (entry.is_regular_file(ec))
                ++count;
        }
        return count;
    }

    void RequestMapsTemplate(SessionContext &ctx, TeaMobiMsgSender &sender)
    {
        vector<Map> &maps = ctx.session.Data().maps;
        size_t i = 0;
        for (; i < maps.size(); ++i)
        {
            if (!ctx.session.IsConnected())
                break;
            Map &map = maps[i];
            ctx.session.Data().mapToReceiveTemplate = &map;
            sender.RequestMapTemplate(map.id);
            int count = 0;
            for (; count < 10; ++count)
            {
                PumpMs(ctx, 1000, [&]() 
                {
                    return ctx.session.Data().mapToReceiveTemplate == nullptr || !ctx.session.IsConnected(); 
                }, true);
                if (ctx.session.Data().mapToReceiveTemplate == nullptr || !ctx.session.IsConnected())
                    break;
            }
            if (ctx.session.Data().mapToReceiveTemplate != nullptr)
                Logger::printf("%s Failed to get map template %d!\n", ctx.tag.c_str(), map.id);
            int extraDelay = (11 - count) * 50 + Utils::RandomInt(-49, 51);
            if (extraDelay > 0)
                PumpMs(ctx, static_cast<uint64_t>(extraDelay), nullptr, true);
            if ((i + 1) % 10 == 0)
                Logger::printf("%s Requested %zu map templates\n", ctx.tag.c_str(), i + 1);
        }
        Logger::printf("%s Requested %zu map templates.\n", ctx.tag.c_str(), i);
        ctx.session.Data().mapToReceiveTemplate = nullptr;
        auto &fw = ctx.session.GetFileWriter();
        error_code ec;
        fs::create_directories(fw.BaseDir(), ec);
        FileWriter::WriteStream(fw.BaseDir() / "MapTemplates.json", [&](ostream &os) 
        {
            os.put('[');
            bool first = true;
            for (const Map &map : maps)
            {
                if (!map.mapTemplate.has_value())
                    continue;
                if (!first)
                    os.put(',');
                first = false;
                const MapTemplate &tpl = *map.mapTemplate;
                os << "{\"id\":" << map.id << ",\"width\":" << tpl.width << ",\"height\":" << tpl.height << ",\"maps\":";
                JsonStream::WriteIntArray(os, tpl.maps);
                os.put('}');
            }
            os.put(']');
        });
        for (Map &map : maps)
            map.mapTemplate.reset();
    }

    void RequestMobsImg(SessionContext &ctx, TeaMobiMsgSender &sender)
    {
        size_t count = ctx.session.Data().mobTemplates.size();
        size_t templateID = 0;
        for (; templateID < count; ++templateID)
        {
            if (!ctx.session.IsConnected())
                break;
            sender.RequestMobTemplate(static_cast<int16_t>(templateID));
            PumpMs(ctx, static_cast<uint64_t>(500 + Utils::RandomInt(-100, 101)), nullptr, true);
            if ((templateID + 1) % 10 == 0)
                Logger::printf("%s Requested %zu mob templates\n", ctx.tag.c_str(), templateID + 1);
        }
        Logger::printf("%s Requested %zu mob templates.\n", ctx.tag.c_str(), templateID);
    }

    bool RequestIcons(SessionContext &ctx, TeaMobiMsgSender &sender)
    {
        if (ctx.session.Data().parts.empty())
            sender.UpdateData();
        PumpMs(ctx, 60000, [&]() { return !ctx.session.Data().parts.empty() || !ctx.session.IsConnected(); }, true);
        if (ctx.session.Data().parts.empty())
        {
            Logger::printf("%s Get parts failed!\n", ctx.tag.c_str());
            return false;
        }
        PumpMs(ctx, 60000, [&]() 
        {
            return (!ctx.session.Data().itemTemplates.empty() && !ctx.session.Data().nClasses.empty()) || !ctx.session.IsConnected(); 
        }, true);
        if (ctx.session.Data().itemTemplates.empty())
        {
            Logger::printf("%s Get item templates failed!\n", ctx.tag.c_str());
            return false;
        }
        if (ctx.session.Data().nClasses.empty())
        {
            Logger::printf("%s Get classes failed!\n", ctx.tag.c_str());
            return false;
        }
        size_t requestedCount = 0;
        unordered_set<int> requestedIcons;
        fs::path iconsDir = ctx.session.GetFileWriter().IconsDir();
        error_code ec;

        auto requestIconById = [&](int id)
        {
            if (id < 0 || !ctx.session.IsConnected())
                return;
            if (!requestedIcons.insert(id).second)
                return;
            fs::path iconPath = iconsDir / (to_string(id) + ".png");
            if (!ctx.session.Data().CanOverwriteIcon(id) && fs::exists(iconPath, ec))
                return;
            sender.RequestIcon(id);
            ++requestedCount;
            PumpMs(ctx, static_cast<uint64_t>(1500 + Utils::RandomInt(-200, 201)), nullptr, true);
            if (requestedCount % 10 == 0)
                Logger::printf("%s Requested %zu icons\n", ctx.tag.c_str(), requestedCount);
        };

        auto requestShuffled = [&](vector<int> &ids)
        {
            while (!ids.empty() && ctx.session.IsConnected())
            {
                int index = Utils::RandomInt(0, static_cast<int>(ids.size()));
                int id = ids[static_cast<size_t>(index)];
                ids[static_cast<size_t>(index)] = ids.back();
                ids.pop_back();
                requestIconById(id);
            }
        };

        //    items -> parts -> skills
        vector<int> itemIconIDs;
        itemIconIDs.reserve(ctx.session.Data().itemTemplates.size());
        for (const ItemTemplate &item : ctx.session.Data().itemTemplates)
            itemIconIDs.push_back(item.icon);
        requestShuffled(itemIconIDs);

        vector<int> partIconIDs;
        partIconIDs.reserve(ctx.session.Data().parts.size());
        for (const Part &part : ctx.session.Data().parts)
        {
            size_t index = (part.type == 1 || part.type == 2) ? 1 : 0; // body, leg
            if (index >= part.pi.size() || part.pi[index].id <= 0)
                continue;
            partIconIDs.push_back(part.pi[index].id);
        }
        requestShuffled(partIconIDs);

        for (const NClass &nClass : ctx.session.Data().nClasses)
        {
            for (const SkillTemplate &skillTemplate : nClass.skillTemplates)
            {
                if (!ctx.session.IsConnected())
                    break;
                requestIconById(skillTemplate.icon);
            }
        }
        Logger::printf("%s Requested %zu referenced icons.\n", ctx.tag.c_str(), requestedCount);

        // 2. Request all remaining icons from 0..maxSmall-1
        vector<int> iconIDs;
        if (ctx.session.Data().maxSmall > 0)
        {
            iconIDs.reserve(static_cast<size_t>(ctx.session.Data().maxSmall));
            for (int i = 0; i < ctx.session.Data().maxSmall; ++i)
                iconIDs.push_back(i);
        }
        requestShuffled(iconIDs);
        Logger::printf("%s Requested %zu icons.\n", ctx.tag.c_str(), requestedCount);
        if (!ctx.session.IsConnected())
            Logger::printf(
                "%s Disconnected while requesting icons (%s)\n", 
                ctx.tag.c_str(), 
                ctx.session.LastDisconnectReason().empty() ? "unknown reason" : ctx.session.LastDisconnectReason().c_str()
            );
        return ctx.session.IsConnected();
    }

    bool GetData(SessionContext &ctx)
    {
        ctx.lastChangeZoneMs = 0;
        auto &sender = static_cast<TeaMobiMsgSender &>(ctx.session.Sender());
        sender.SetClientType(CLIENT_TYPE, ZOOM_LEVEL, SCREEN_WIDTH / ZOOM_LEVEL, SCREEN_HEIGHT / ZOOM_LEVEL);
        ctx.session.Data().zoomLevel = ZOOM_LEVEL;
        PumpMs(ctx, 2000);
        sender.ImageSource();
        PumpMs(ctx, 1000);
        if (ctx.session.Data().saveIcon && !ctx.saveIconFailed)
        {
            fs::path resDir = ctx.session.GetFileWriter().ResourcesDir();
            error_code ec;
            fs::create_directories(resDir, ec);
            Logger::printf("%s Downloading data...\n", ctx.tag.c_str());
            sender.GetResource(1);
            int count = 0;
            int countDiff = 0;
            size_t lastDownloadedFilesCount = 0;
            while (!ctx.session.Data().allResourceLoaded)
            {
                if (!ctx.session.IsConnected())
                    return false;
                PumpMs(ctx, 1000, [&]() { return ctx.session.Data().allResourceLoaded || !ctx.session.IsConnected(); });
                if (ctx.session.Data().allResourceLoaded)
                    break;
                ++count;
                if (count >= 30)
                {
                    size_t downloadedFilesCount = CountFilesInDir(resDir);
                    Logger::printf("%s Downloaded %zu files\n", ctx.tag.c_str(), downloadedFilesCount);
                    if (downloadedFilesCount == lastDownloadedFilesCount)
                    {
                        ++countDiff;
                        if (countDiff >= 10)
                        {
                            ctx.session.Disconnect();
                            ctx.saveIconFailed = true;
                            return false;
                        }
                    }
                    else
                        countDiff = 0;
                    lastDownloadedFilesCount = downloadedFilesCount;
                    count = 0;
                }
            }
            Logger::printf("%s Downloaded %zu files.\n", ctx.tag.c_str(), CountFilesInDir(resDir));
        }
        if (!LoginWithRetries(ctx))
            return false;
        if (ctx.session.Data().saveIcon)
        {
            if (!ctx.session.Data().mapTileIDs || ctx.session.Data().mapTileIDs->empty())
                Logger::printf("%s No map tile IDs found, skipping map templates...\n", ctx.tag.c_str());
            else
            {
                auto &fw = ctx.session.GetFileWriter();
                error_code ec;
                fs::create_directories(fw.BaseDir(), ec);
                FileWriter::WriteStream(fw.BaseDir() / "MapTileIDs.json", [&](ostream &os)
                {
                    os.put('{');
                    bool first = true;
                    for (const auto &kv : *ctx.session.Data().mapTileIDs)
                    {
                        if (!first)
                            os.put(',');
                        first = false;
                        os << '"' << kv.first << "\":" << kv.second;
                    }
                    os.put('}');
                });
                RequestMapsTemplate(ctx, sender);
            }
            RequestMobsImg(ctx, sender);
        }
        else
        {
            if (ctx.session.Data().parts.empty())
                sender.UpdateData();
            PumpMs(ctx, 60000, [&]()
            {
                const GameData &d = ctx.session.Data();
                return
                    (
                        !d.parts.empty() &&
                        !d.itemTemplates.empty() &&
                        !d.nClasses.empty() &&
                        !d.maps.empty() &&
                        !d.npcTemplates.empty() &&
                        !d.mobTemplates.empty() &&
                        !d.itemOptionTemplates.empty()
                    )
                    || !ctx.session.IsConnected(); }
            , true);
        }
        return true;
    }

    template <typename T>
    void WriteJsonArrayAndFree(const fs::path &dir, const char *filename, vector<T> &items)
    {
        if (items.empty())
            return;
        FileWriter::WriteStream(dir / filename, [&](ostream &os) 
        {
            JsonStream::WriteArray(os, items);
        });
        vector<T>().swap(items);
    }

    void CaptureIconMetadata(SharedIconPlan &plan, const GameData &data, bool isAssetSession)
    {
        if (data.maxSmall <= 0 && data.itemTemplates.empty() && data.parts.empty() && data.nClasses.empty())
            return;
        lock_guard<mutex> lock(plan.mtx);
        if (plan.fromAssetSession && !isAssetSession)
            return;
        if (plan.hasData && !isAssetSession && data.maxSmall <= plan.maxSmall)
            return;

        unordered_set<int> seen;
        vector<int> refs;
        refs.reserve(data.itemTemplates.size() + data.parts.size() + 128);

        for (const ItemTemplate &item : data.itemTemplates)
        {
            if (item.icon >= 0 && seen.insert(item.icon).second)
                refs.push_back(item.icon);
        }
        for (const Part &part : data.parts)
        {
            size_t index = (part.type == 1 || part.type == 2) ? 1 : 0;
            if (index >= part.pi.size() || part.pi[index].id <= 0)
                continue;
            int id = part.pi[index].id;
            if (seen.insert(id).second)
                refs.push_back(id);
        }
        for (const NClass &nClass : data.nClasses)
        {
            for (const SkillTemplate &skillTemplate : nClass.skillTemplates)
            {
                if (skillTemplate.icon >= 0 && seen.insert(skillTemplate.icon).second)
                    refs.push_back(skillTemplate.icon);
            }
        }

        plan.maxSmall = max(plan.maxSmall, static_cast<int>(data.maxSmall));
        if (!refs.empty())
            plan.referencedIds = std::move(refs);
        plan.hasData = true;
        if (isAssetSession)
            plan.fromAssetSession = true;
    }

    vector<int> BuildIconQueue(
        const SharedIconPlan &plan,
        const fs::path &iconsDir,
        const vector<int> &overwriteIconIDs,
        int iconPart,
        int iconParts
    )
    {
        auto inSelectedPart = [&](int id)
        {
            if (iconParts <= 1 || iconPart < 1 || iconPart > iconParts)
                return true;
            return (id % iconParts) == (iconPart - 1);
        };
        auto canOverwrite = [&](int id)
        {
            if (overwriteIconIDs.empty())
                return false;
            return find(overwriteIconIDs.begin(), overwriteIconIDs.end(), id) != overwriteIconIDs.end();
        };

        auto shuffleVec = [](vector<int> &v)
        {
            for (size_t i = v.size(); i > 1; --i)
            {
                int j = Utils::RandomInt(0, static_cast<int>(i));
                swap(v[i - 1], v[static_cast<size_t>(j)]);
            }
        };

        error_code ec;
        unordered_set<int> seen;
        vector<int> refs;
        refs.reserve(plan.referencedIds.size());
        for (int id : plan.referencedIds)
        {
            if (id < 0 || !inSelectedPart(id) || !seen.insert(id).second)
                continue;
            fs::path p = iconsDir / (to_string(id) + ".png");
            if (!canOverwrite(id) && fs::exists(p, ec))
                continue;
            refs.push_back(id);
        }
        shuffleVec(refs);

        vector<int> rest;
        if (plan.maxSmall > 0)
        {
            rest.reserve(static_cast<size_t>(plan.maxSmall));
            for (int id = 0; id < plan.maxSmall; ++id)
            {
                if (!inSelectedPart(id) || !seen.insert(id).second)
                    continue;
                fs::path p = iconsDir / (to_string(id) + ".png");
                if (!canOverwrite(id) && fs::exists(p, ec))
                    continue;
                rest.push_back(id);
            }
            shuffleVec(rest);
        }

        Logger::printf(
            "[IconsPhase] Queue built (part %d/%d): %zu referenced + %zu remaining = %zu total (maxSmall=%d)\n",
            iconParts > 1 ? iconPart : 1,
            iconParts > 1 ? iconParts : 1,
            refs.size(),
            rest.size(),
            refs.size() + rest.size(),
            plan.maxSmall
        );

        refs.insert(refs.end(), rest.begin(), rest.end());
        return refs;
    }

    bool RunIconSliceWorker(const SessionConfig &cfg, const AppConfig &appConfig, const vector<int> &slice)
    {
        if (slice.empty())
            return true;

        fs::path dataPath = fs::path(MAIN_STORAGE_PATH "/DataNRO") / cfg.type / cfg.folderName;
        error_code ec;
        fs::create_directories(dataPath, ec);

        SessionContext ctx;
        ctx.cfg = cfg;
        ctx.tag = "[" + cfg.type + "/" + cfg.folderName + "/Icons]";
        if (!CreateSessionForType(cfg, ctx.session))
            return false;
        RegisterEventListeners(ctx);
        ctx.session.Data().path = dataPath.string();
        ctx.session.Data().saveIcon = true; // enable ReadIcon saving only
        ctx.session.Data().overwriteIconIDs = appConfig.overwriteIconIDs;

        size_t pos = 0;
        size_t totalSent = 0;
        size_t batchNo = 0;
        int consecutiveFails = 0;

        while (pos < slice.size())
        {
            ++batchNo;
            ctx.session.Disconnect();
            ctx.session.Data().Reset();
            ctx.session.Data().path = dataPath.string();
            ctx.session.Data().saveIcon = true;
            ctx.session.Data().overwriteIconIDs = appConfig.overwriteIconIDs;
            ctx.loggedIn = false;

            if (!ConnectWithRetries(ctx))
            {
                ++consecutiveFails;
                Logger::printf("%s Batch #%zu connect failed (%d/3)\n", ctx.tag.c_str(), batchNo, consecutiveFails);
                if (consecutiveFails >= 3)
                    return false;
                PumpMs(ctx, 5000);
                continue;
            }

            auto &sender = static_cast<TeaMobiMsgSender &>(ctx.session.Sender());
            sender.SetClientType(CLIENT_TYPE, ZOOM_LEVEL, SCREEN_WIDTH / ZOOM_LEVEL, SCREEN_HEIGHT / ZOOM_LEVEL);
            ctx.session.Data().zoomLevel = ZOOM_LEVEL;
            PumpMs(ctx, 1500);
            sender.ImageSource();
            PumpMs(ctx, 1000);

            if (!LoginWithRetries(ctx))
            {
                ++consecutiveFails;
                Logger::printf("%s Batch #%zu login failed (%d/3)\n", ctx.tag.c_str(), batchNo, consecutiveFails);
                ctx.session.Disconnect();
                if (consecutiveFails >= 3)
                    return false;
                PumpMs(ctx, 5000);
                continue;
            }

            consecutiveFails = 0;
            size_t batchEnd = min(pos + ICON_BATCH_SIZE, slice.size());
            size_t batchSent = 0;
            fs::path iconsDir = ctx.session.GetFileWriter().IconsDir();
            Logger::printf(
                "%s Batch #%zu: requesting %zu icon(s) (%zu/%zu)...\n",
                ctx.tag.c_str(),
                batchNo,
                batchEnd - pos,
                pos,
                slice.size()
            );

            while (pos < batchEnd && ctx.session.IsConnected())
            {
                int id = slice[pos++];
                fs::path iconPath = iconsDir / (to_string(id) + ".png");
                if (!ctx.session.Data().CanOverwriteIcon(id) && fs::exists(iconPath, ec))
                    continue;
                sender.RequestIcon(id);
                ++batchSent;
                ++totalSent;
                PumpMs(ctx, static_cast<uint64_t>(500 + Utils::RandomInt(-100, 101)), nullptr, true);
            }

            // Brief grace wait for final in-flight responses in this batch
            if (ctx.session.IsConnected() && batchSent > 0)
                PumpMs(ctx, 3000, nullptr, true);

            Logger::printf(
                "%s Batch #%zu done (sent=%zu, totalSent=%zu, progress=%zu/%zu)\n",
                ctx.tag.c_str(),
                batchNo,
                batchSent,
                totalSent,
                pos,
                slice.size()
            );
            ctx.session.Disconnect();
            if (pos < slice.size())
                PumpMs(ctx, 3000);
        }

        Logger::printf("%s Finished slice (totalSent=%zu/%zu).\n", ctx.tag.c_str(), totalSent, slice.size());
        return true;
    }

    bool RunSession(const SessionConfig &cfg, const AppConfig &appConfig, SharedIconPlan &iconPlan)
    {
        fs::path dataPath = fs::path(MAIN_STORAGE_PATH "/DataNRO") / cfg.type / cfg.folderName;
        error_code ec;
        fs::create_directories(dataPath, ec);
        if (ec)
        {
            Logger::printf(
                "[%s] Failed to create data directory %s: %s\n", 
                cfg.folderName.c_str(),
                dataPath.string().c_str(),
                ec.message().c_str()
            );
            return false;
        }
        SessionContext ctx;
        ctx.cfg = cfg;
        ctx.tag = "[" + cfg.type + "/" + cfg.folderName + "]";
        if (!CreateSessionForType(cfg, ctx.session))
            return false;
        RegisterEventListeners(ctx);
        ctx.session.Data().path = dataPath.string();
        ctx.session.Data().saveIcon = cfg.downloadSharedAssets;
        ctx.session.Data().overwriteIconIDs = appConfig.overwriteIconIDs;
        int count = 0;
        for (; count < 3; ++count)
        {
            ctx.session.Disconnect();
            ctx.session.Data().Reset();
            if (!ConnectWithRetries(ctx))
            {
                Logger::printf(
                    "%s Failed to connect to %s:%u (attempt %d/3)!\n",
                    ctx.tag.c_str(),
                    cfg.host.c_str(),
                    cfg.port,
                    count + 1
                );
                continue;
            }
            if (!GetData(ctx))
            {
                if (ctx.saveIconFailed)
                {
                    Logger::printf(
                        "%s Failed to get data from %s:%u (timed out)! Retrying without download...\n",
                        ctx.tag.c_str(),
                        cfg.host.c_str(),
                        cfg.port
                    );
                    --count;
                }
                else
                {
                    Logger::printf(
                        "%s Failed to get data from %s:%u (attempt %d/3)%s%s!\n",
                        ctx.tag.c_str(),
                        cfg.host.c_str(),
                        cfg.port,
                        count + 1,
                        ctx.session.LastDisconnectReason().empty() ? "" : ": ",
                        ctx.session.LastDisconnectReason().c_str()
                    );
                }
                continue;
            }
            break;
        }
        if (count == 3)
        {
            Logger::printf(
                "%s Failed to get data from %s:%u after 3 attempts!\n",
                ctx.tag.c_str(),
                cfg.host.c_str(),
                cfg.port
            );
            return false;
        }
        Logger::printf(
            "%s Disconnect from %s:%u in 20s...\n",
            ctx.tag.c_str(),
            ctx.session.Host().c_str(),
            ctx.session.Port()
        );
        PumpMs(ctx, 20000);
        ctx.session.Disconnect();
        Logger::printf(
            "%s Writing data to %s/...\n",
            ctx.tag.c_str(),
            ctx.session.Data().path.c_str()
        );
        if (IsVietnameseServer(cfg))
            CaptureIconMetadata(iconPlan, ctx.session.Data(), cfg.downloadSharedAssets);
        if (ctx.session.Data().saveIcon)
        {
            WriteJsonArrayAndFree(
                ctx.session.GetFileWriter().BaseDir(), 
                "MobTemplateEffectData.json", 
                ctx.session.Data().mobTemplateEffectData
            );
        }
        WriteJsonArrayAndFree(dataPath, "Maps.json", ctx.session.Data().maps);
        WriteJsonArrayAndFree(dataPath, "NpcTemplates.json", ctx.session.Data().npcTemplates);
        WriteJsonArrayAndFree(dataPath, "MobTemplates.json", ctx.session.Data().mobTemplates);
        WriteJsonArrayAndFree(dataPath, "ItemOptionTemplates.json", ctx.session.Data().itemOptionTemplates);
        WriteJsonArrayAndFree(dataPath, "NClasses.json", ctx.session.Data().nClasses);
        WriteJsonArrayAndFree(dataPath, "ItemTemplates.json", ctx.session.Data().itemTemplates);
        WriteJsonArrayAndFree(dataPath, "Parts.json", ctx.session.Data().parts);
        FileWriter::WriteAllText(dataPath / "LastUpdated", Utils::UtcNowIso8601());
        Logger::printf("%s Done.\n", ctx.tag.c_str());
        return true;
    }

    void PrepareSharedDirs(const AppConfig &appConfig)
    {
        vector<string> types;
        for (const SessionConfig &s : appConfig.sessions)
        {
            if (find(types.begin(), types.end(), s.type) == types.end())
                types.push_back(s.type);
        }
        error_code ec;
        for (const string &type : types)
        {
            fs::path typeDir = fs::path(MAIN_STORAGE_PATH "/DataNRO") / type;
            bool anySaveIcons = any_of(appConfig.sessions.begin(), appConfig.sessions.end(), [&](const SessionConfig &s) 
            {
                return s.type == type && s.downloadSharedAssets; 
            });
            if (anySaveIcons)
            {
                fs::path resDir = typeDir / "Resources";
                if (fs::exists(resDir, ec))
                    fs::remove_all(resDir, ec);
            }
            if (!appConfig.overwriteIconIDs.empty())
            {
                fs::path iconsDir = typeDir / "Icons";
                for (int iconId : appConfig.overwriteIconIDs)
                {
                    if (iconId < 0)
                        continue;
                    fs::path iconPath = iconsDir / (to_string(iconId) + ".png");
                    if (fs::exists(iconPath, ec))
                        fs::remove(iconPath, ec);
                }
            }
        }
    }
} // namespace

int main(int argc, char *argv[])
{
    signal(SIGPIPE, SIG_IGN);
    Logger::printf("DataNRO HeadlessClient (vG-421WD MIPS32r2)\n");
    CliOptions cliOpts;
    if (!ParseCliOptions(argc, argv, cliOpts))
    {
        PrintUsage(argc > 0 ? argv[0] : "datanro");
        return 1;
    }
    if (cliOpts.showHelp)
    {
        PrintUsage(argc > 0 ? argv[0] : "datanro");
        return 0;
    }
    Logger::printf("Loading config from %s...\n", cliOpts.configPath.string().c_str());
    AppConfig appConfig;
    if (!LoadConfig(cliOpts.configPath, appConfig))
        return 1;
    if (cliOpts.hasMaxRunSeconds)
    {
        appConfig.maxRunSeconds = cliOpts.maxRunSeconds;
        Logger::printf("Override MAX_RUN_SECONDS = %d\n", appConfig.maxRunSeconds);
    }
    if (cliOpts.hasOverwriteIcons)
    {
        appConfig.overwriteIconIDs = cliOpts.overwriteIconIDs;
        Logger::printf("Override OVERWRITE_ICONS (%zu id(s))\n", appConfig.overwriteIconIDs.size());
    }
    if (cliOpts.iconParts < 1)
    {
        Logger::printf("Invalid --icon-parts: %d (must be >= 1)\n", cliOpts.iconParts);
        return 1;
    }
    if (cliOpts.iconParts > 1 && (cliOpts.iconPart < 1 || cliOpts.iconPart > cliOpts.iconParts))
    {
        Logger::printf("Invalid --icon-part: %d (must be in 1..%d)\n", cliOpts.iconPart, cliOpts.iconParts);
        return 1;
    }
    if (cliOpts.iconParts > 1)
        Logger::printf("Icon partition: part %d/%d (iconsOnly=%s)\n", cliOpts.iconPart, cliOpts.iconParts, cliOpts.iconsOnly ? "true" : "false");

    Logger::printf("Loaded %zu session(s). Storage root: %s\n", appConfig.sessions.size(), MAIN_STORAGE_PATH "/DataNRO");
    if (!cliOpts.iconsOnly)
        PrepareSharedDirs(appConfig);
    mutex watchdogMutex;
    condition_variable watchdogCv;
    bool stopWatchdog = false;
    thread watchdogThread;
    if (appConfig.maxRunSeconds > 0)
    {
        ::alarm(static_cast<unsigned int>(appConfig.maxRunSeconds));
        int maxRun = appConfig.maxRunSeconds;
        watchdogThread = thread([&watchdogMutex, &watchdogCv, &stopWatchdog, maxRun]() 
        {
            Logger::printf("DataNRO.HeadlessClient will run for %d seconds!\n", maxRun);
            for (int i = 0; i < 10; ++i)
            {
                unique_lock<mutex> lock(watchdogMutex);
                if (watchdogCv.wait_for(lock, chrono::milliseconds(static_cast<int64_t>(maxRun) * 1000 / 10), [&stopWatchdog]() { return stopWatchdog; }))
                    return;
                Logger::printf("DataNRO.HeadlessClient has been running for %d seconds...\n", (i + 1) * maxRun / 10);
            }
            Logger::printf("DataNRO.HeadlessClient has been running for %d seconds, exiting...\n", maxRun);
            _Exit(1);
        });
    }

    SharedIconPlan iconPlan;
    vector<uint8_t> results;

    if (cliOpts.iconsOnly)
    {
        // Fast metadata fetch from one Vietnamese session (no JSON/Resources/Map/Mob downloads)
        Logger::printf("=== PHASE 1 (icons-only): Fetching icon metadata ===\n");
        const SessionConfig *metaCfg = nullptr;
        for (const SessionConfig &s : appConfig.sessions)
        {
            if (s.type == "TeaMobi" && s.downloadSharedAssets)
            {
                metaCfg = &s;
                break;
            }
        }
        if (!metaCfg)
        {
            for (const SessionConfig &s : appConfig.sessions)
            {
                if (s.type == "TeaMobi" && IsVietnameseServer(s))
                {
                    metaCfg = &s;
                    break;
                }
            }
        }
        if (metaCfg)
        {
            SessionConfig lite = *metaCfg;
            lite.downloadSharedAssets = false;
            results.push_back(RunSession(lite, appConfig, iconPlan) ? 1 : 0);
        }
    }
    else
    {
        // Phase 1: Collect JSON data (all sessions) + shared Resources/MapTemplates/MobImg (downloadSharedAssets session)
        Logger::printf("=== PHASE 1: Collecting JSON data & shared assets ===\n");
        vector<thread> workers;
        results.assign(appConfig.sessions.size(), 0);
        workers.reserve(appConfig.sessions.size());
        for (size_t i = 0; i < appConfig.sessions.size(); ++i)
        {
            workers.emplace_back([&appConfig, &results, &iconPlan, i]() 
            {
                results[i] = RunSession(appConfig.sessions[i], appConfig, iconPlan) ? 1 : 0;
            });
        }
        for (auto &t : workers)
            t.join();
    }

    // Phase 2: Reconnect all Vietnamese servers in parallel and download icons in batches of ICON_BATCH_SIZE
    vector<const SessionConfig *> vnSessions;
    for (const SessionConfig &s : appConfig.sessions)
    {
        if (s.type == "TeaMobi" && IsVietnameseServer(s))
            vnSessions.push_back(&s);
    }

    bool iconsOk = true;
    if (!vnSessions.empty() && iconPlan.hasData)
    {
        fs::path iconsDir = fs::path(MAIN_STORAGE_PATH "/DataNRO") / "TeaMobi" / "Icons";
        vector<int> iconQueue = BuildIconQueue(iconPlan, iconsDir, appConfig.overwriteIconIDs, cliOpts.iconPart, cliOpts.iconParts);
        if (!iconQueue.empty())
        {
            Logger::printf(
                "=== PHASE 2: Downloading %zu icon(s) across %zu Vietnamese server(s) (batch=%zu) ===\n",
                iconQueue.size(),
                vnSessions.size(),
                ICON_BATCH_SIZE
            );
            vector<vector<int>> slices(vnSessions.size());
            for (size_t idx = 0; idx < iconQueue.size(); ++idx)
                slices[idx % vnSessions.size()].push_back(iconQueue[idx]);

            vector<thread> iconWorkers;
            vector<uint8_t> iconResults(vnSessions.size(), 0);
            iconWorkers.reserve(vnSessions.size());
            for (size_t i = 0; i < vnSessions.size(); ++i)
            {
                iconWorkers.emplace_back([&appConfig, &vnSessions, &slices, &iconResults, i]()
                {
                    iconResults[i] = RunIconSliceWorker(*vnSessions[i], appConfig, slices[i]) ? 1 : 0;
                });
            }
            for (auto &t : iconWorkers)
                t.join();
            iconsOk = any_of(iconResults.begin(), iconResults.end(), [](uint8_t ok) { return ok != 0; });
            Logger::printf("=== PHASE 2 finished ===\n");
        }
        else
        {
            Logger::printf("=== PHASE 2: All icons already exist, nothing to download ===\n");
        }
    }
    else
    {
        Logger::printf("=== PHASE 2: Skipped (no VN sessions or no icon metadata) ===\n");
    }

    if (watchdogThread.joinable())
    {
        {
            lock_guard<mutex> lock(watchdogMutex);
            stopWatchdog = true;
        }
        watchdogCv.notify_all();
        watchdogThread.join();
    }
    bool allSuccess = all_of(results.begin(), results.end(), [](uint8_t ok) { return ok != 0; }) && iconsOk;
    return allSuccess ? 0 : 1;
}