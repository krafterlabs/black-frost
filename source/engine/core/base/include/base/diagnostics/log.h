#pragma once

#include <base/types.h>

#include <array>
#include <atomic>
#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace bfrost {

    enum class LogLevel : u8 {
        Trace,
        Info,
        Warn,
        Error,
        Critical
    };

    enum class Channel : u8 {
        Engine,
        Base,
        Game,
        Count
    };

    inline constexpr LogLevel COMPILED_LOG_LEVEL = BFROST_DEV_TOOLS ? LogLevel::Trace : LogLevel::Info;

    struct FileRotation {
    public:
        u32 Megabytes = 5;
        u32 Files = 3;
    };

    namespace detail {
        class LogSinks;
    }  // namespace detail

    class Log {
    public:
        [[nodiscard]] static Log& Instance();

        Log(const Log&) = delete;
        Log& operator=(const Log&) = delete;
        Log(Log&&) = delete;
        Log& operator=(Log&&) = delete;

        void SetLevel(Channel channel, LogLevel level);

        [[nodiscard]] bool OpenFile(std::string_view path, FileRotation rotation = {});

        template <typename... Args>
        void Write(Channel channel, LogLevel level, std::format_string<Args...> format, Args&&... args) {
            Emit(channel, level, std::format(format, std::forward<Args>(args)...));
        }

        [[nodiscard]] bool IsEnabled(Channel channel, LogLevel level) const {
            return level >= LogLevel::Error ||
                   level >= Levels[static_cast<usize>(channel)].load(std::memory_order_relaxed);
        }

    private:
        Log();
        ~Log();

        void Emit(Channel channel, LogLevel level, std::string_view message);

    private:
        std::array<std::atomic<LogLevel>, static_cast<usize>(Channel::Count)> Levels{};
        std::unique_ptr<detail::LogSinks> Sinks;
    };

}  // namespace bfrost
