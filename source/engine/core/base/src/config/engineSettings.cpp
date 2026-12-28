#include <base/config/engineSettings.h>
#include <base/diagnostics/logMacros.h>

#include <array>
#include <filesystem>
#include <utility>

namespace bfrost {
    namespace {

        constexpr std::array<std::pair<std::string_view, LogLevel>, 5> LEVEL_NAMES{{
            {"trace", LogLevel::Trace},
            {"info", LogLevel::Info},
            {"warn", LogLevel::Warn},
            {"error", LogLevel::Error},
            {"critical", LogLevel::Critical},
        }};

        constexpr std::array<std::pair<std::string_view, Channel>, static_cast<usize>(Channel::Count)> CHANNEL_KEYS{{
            {"engine", Channel::Engine},
            {"base", Channel::Base},
            {"game", Channel::Game},
        }};

        std::optional<LogLevel> ParseLevel(std::string_view name) {
            for (const auto& [levelName, level] : LEVEL_NAMES) {
                if (levelName == name) {
                    return level;
                }
            }
            return std::nullopt;
        }

    }  // namespace

    void ApplyLogSettings(const Config& settings) {
        for (const auto& [key, channel] : CHANNEL_KEYS) {
            const std::optional<std::string_view> name = settings.Find("log", key);
            if (!name) {
                continue;
            }
            if (const std::optional<LogLevel> level = ParseLevel(*name)) {
                Log::Instance().SetLevel(channel, *level);
            } else {
                BFROST_LOG_WARN(Base, "unknown log level channel={} level={}", key, *name);
            }
        }

        const std::optional<std::string_view> file = settings.Find("log", "file");
        const FileRotation defaults;
        const FileRotation rotation{settings.ReadU32("log", "fileMegabytes", defaults.Megabytes),
                                    settings.ReadU32("log", "fileCount", defaults.Files)};
        if (file && !file->empty() && !Log::Instance().OpenFile(*file, rotation)) {
            BFROST_LOG_WARN(Base, "log file not opened path={}", *file);
        }
    }

    bool LoadEngineSettings(Config& settings, std::string_view directory) {
        const std::filesystem::path root(directory);

        const bool isLoaded = settings.Load((root / "engine.ini").string());
        if (!isLoaded) {
            BFROST_LOG_WARN(Base, "engine settings not read, using defaults directory={}", directory);
        }

        const std::filesystem::path user = root / "user.ini";
        if (std::filesystem::exists(user) && !settings.Load(user.string())) {
            BFROST_LOG_WARN(Base, "user settings have a bad line path={}", user.string());
        }

        ApplyLogSettings(settings);
        return isLoaded;
    }

}  // namespace bfrost
