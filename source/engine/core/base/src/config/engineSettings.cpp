#include <base/config/engineSettings.h>
#include <base/diagnostics/logMacros.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <system_error>
#include <utility>

namespace bfrost
{
    namespace
    {

        constexpr std::array<std::pair<std::string_view, LogLevel>, 5> LEVEL_NAMES{{
            {"trace", LogLevel::Trace},
            {"info", LogLevel::Info},
            {"warn", LogLevel::Warn},
            {"error", LogLevel::Error},
            {"critical", LogLevel::Critical},
        }};

        std::optional<LogLevel> ParseLevel(std::string_view name)
        {
            for (const auto& [levelName, level] : LEVEL_NAMES)
            {
                if (levelName == name)
                {
                    return level;
                }
            }

            return std::nullopt;
        }

        bool StaysInTheWorkingFolder(const std::filesystem::path& path)
        {
            return !path.has_root_path() && std::ranges::find(path, "..") == path.end();
        }

    }  // namespace

    void ApplyLogSettings(const Config& settings)
    {
        for (usize index = 0; index < CHANNEL_NAMES.size(); ++index)
        {
            const std::string_view key = CHANNEL_NAMES[index];
            const std::optional<std::string> name = settings.Find("logLevels", key);
            if (!name)
            {
                continue;
            }

            if (const std::optional<LogLevel> level = ParseLevel(*name))
            {
                Log::Instance().SetLevel(static_cast<Channel>(index), *level);
            }
            else
            {
                BFROST_LOG_WARN(Base, "unknown log level channel={} level={}", key, *name);
            }
        }

        const std::optional<std::string> file = settings.Find("log", "file");
        const FileRotation defaults;
        const FileRotation rotation{settings.ReadU32("log", "fileMegabytes", defaults.Megabytes),
                                    settings.ReadU32("log", "fileCount", defaults.Files)};
        if (!file || file->empty())
        {
            return;
        }

        if (!StaysInTheWorkingFolder(*file))
        {
            BFROST_LOG_WARN(Base, "log file refused key=file reason=outside-working-folder");
        }
        else if (!Log::Instance().OpenFile(*file, rotation))
        {
            BFROST_LOG_WARN(Base, "log file not opened path={}", *file);
        }
    }

    bool LoadEngineSettings(Config& settings, std::string_view directory)
    {
        const std::filesystem::path root(directory);

        const bool isLoaded = settings.Load((root / "engine.ini").string());
        if (!isLoaded)
        {
            BFROST_LOG_WARN(Base, "engine settings are missing or have a bad line directory={}", directory);
        }

        const std::filesystem::path user = root / "user.ini";
        std::error_code unreadable;

        const bool hasUserFile = std::filesystem::exists(user, unreadable);
        if (hasUserFile && !settings.Load(user.string()))
        {
            BFROST_LOG_WARN(Base, "user settings have a bad line path={}", user.string());
        }

        ApplyLogSettings(settings);
        if (hasUserFile)
        {
            for (const std::string& key : settings.KeysOnlyInTheLastFile())
            {
                BFROST_LOG_WARN(Base, "unknown user setting key={}", key);
            }
        }

        return isLoaded;
    }

}  // namespace bfrost
