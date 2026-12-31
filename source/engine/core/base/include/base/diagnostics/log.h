#pragma once

#include <base/types.h>

#include <array>
#include <atomic>
#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace bfrost
{

    enum class LogLevel : u8
    {
        Trace,
        Info,
        Warn,
        Error,
        Critical
    };

    enum class Channel : u8
    {
        Engine,
        Base,
        Game,
        Count
    };

    inline constexpr auto CHANNEL_NAMES = std::to_array<std::string_view>({"engine", "base", "game"});
    static_assert(CHANNEL_NAMES.size() == static_cast<usize>(Channel::Count), "name every channel");

    inline constexpr LogLevel COMPILED_LOG_LEVEL = BFROST_DEV_TOOLS ? LogLevel::Trace : LogLevel::Info;

    inline constexpr LogLevel DEFAULT_LOG_LEVEL = BFROST_OPTIMIZED ? LogLevel::Info : LogLevel::Trace;

    struct FileRotation
    {
    public:
        u32 Megabytes = 5;
        u32 Files = 3;
    };

    namespace detail
    {
        class LogSinks;
    }  // namespace detail

    class Log
    {
    public:
        static Log& Instance();

        void SetLevel(Channel channel, LogLevel level);

        bool OpenFile(std::string_view path, FileRotation rotation = {});

        void KeepLines(u32 count);
        std::vector<std::string> Lines() const;
        u64 Written() const;

        template <typename... Args>
        void Write(Channel channel, LogLevel level, std::format_string<Args...> format, Args&&... args)
        {
            Emit(channel, level, std::format(format, std::forward<Args>(args)...));
        }

        bool IsEnabled(Channel channel, LogLevel level) const
        {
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
