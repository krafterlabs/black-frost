#include "log/logSinks.h"

#include <base/diagnostics/log.h>

namespace bfrost
{

    Log& Log::Instance()
    {
        static Log log;
        return log;
    }

    Log::Log() : Sinks(std::make_unique<detail::LogSinks>())
    {
        for (std::atomic<LogLevel>& level : Levels)
        {
            level.store(DEFAULT_LOG_LEVEL, std::memory_order_relaxed);
        }
    }

    Log::~Log() = default;

    void Log::SetLevel(Channel channel, LogLevel level)
    {
        Levels[static_cast<usize>(channel)].store(level, std::memory_order_relaxed);
    }

    bool Log::OpenFile(std::string_view path, FileRotation rotation)
    {
        return Sinks->OpenFile(path, rotation);
    }

    void Log::KeepLines(u32 count)
    {
        Sinks->KeepLines(count);
    }

    std::vector<std::string> Log::Lines() const
    {
        return Sinks->Lines();
    }

    u64 Log::Written() const
    {
        return Sinks->Written();
    }

    void Log::Emit(Channel channel, LogLevel level, std::string_view message)
    {
        Sinks->Write(channel, level, message);
    }

}  // namespace bfrost
