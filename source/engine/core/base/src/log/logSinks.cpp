#include "log/logSinks.h"

#include "log/levelNameFlag.h"

#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <system_error>

namespace bfrost::detail {
    namespace {

        constexpr usize BYTES_PER_MEGABYTE = 1024UL * 1024UL;
        constexpr u32 SPDLOG_MOST_FILES = 200'000;

        constexpr std::array<const char*, static_cast<usize>(Channel::Count)> CHANNEL_NAMES{
            "bfrost::engine",
            "bfrost::base",
            "bfrost::game",
        };

        spdlog::level::level_enum ToSpdlog(LogLevel level) {
            switch (level) {
            case LogLevel::Trace:
                return spdlog::level::trace;
            case LogLevel::Info:
                return spdlog::level::info;
            case LogLevel::Warn:
                return spdlog::level::warn;
            case LogLevel::Error:
                return spdlog::level::err;
            case LogLevel::Critical:
                return spdlog::level::critical;
            }
            return spdlog::level::critical;
        }

        std::unique_ptr<spdlog::formatter> MakeFormatter() {
            auto formatter = std::make_unique<spdlog::pattern_formatter>();
            formatter->add_flag<LevelNameFlag>('*').set_pattern("%^[%n] %H:%M:%S.%e: %*:%$ %v");
            return formatter;
        }

        spdlog::color_mode ColourMode() {
            const bool isDisabled = std::getenv("NO_COLOR") != nullptr;  // NOLINT(concurrency-mt-unsafe)
            return isDisabled ? spdlog::color_mode::never : spdlog::color_mode::automatic;
        }

    }  // namespace

    LogSinks::LogSinks() {
        Fanout->add_sink(std::make_shared<spdlog::sinks::stderr_color_sink_mt>(ColourMode()));
        Fanout->set_formatter(MakeFormatter());
        for (usize index = 0; index < Loggers.size(); ++index) {
            Loggers[index] = std::make_shared<spdlog::logger>(CHANNEL_NAMES[index], Fanout);
            Loggers[index]->set_level(spdlog::level::trace);
            Loggers[index]->flush_on(spdlog::level::info);
        }
    }

    bool LogSinks::OpenFile(std::string_view path, FileRotation rotation) {
        const std::filesystem::path file(path);
        std::error_code error;
        std::filesystem::create_directories(file.parent_path(), error);
        if (!std::ofstream(file, std::ios::app).is_open()) {
            return false;
        }

        const std::scoped_lock lock(FileGuard);
        if (File) {
            Fanout->remove_sink(File);
        }
        const usize megabytes =
            std::clamp<usize>(rotation.Megabytes, 1, std::numeric_limits<usize>::max() / BYTES_PER_MEGABYTE);
        File = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
            file.string(), megabytes * BYTES_PER_MEGABYTE, std::min(rotation.Files, SPDLOG_MOST_FILES), true);
        File->set_formatter(MakeFormatter());
        Fanout->add_sink(File);
        return true;
    }

    void LogSinks::Write(Channel channel, LogLevel level, std::string_view message) {
        Loggers[static_cast<usize>(channel)]->log(ToSpdlog(level), message);
    }

}  // namespace bfrost::detail
