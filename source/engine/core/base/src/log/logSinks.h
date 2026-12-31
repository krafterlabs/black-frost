#pragma once

#include <base/diagnostics/log.h>

#include <spdlog/sinks/dist_sink.h>
#include <spdlog/sinks/ringbuffer_sink.h>
#include <spdlog/spdlog.h>

#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace bfrost::detail
{

    class LogSinks
    {
    public:
        LogSinks();

        bool OpenFile(std::string_view path, FileRotation rotation);

        void Write(Channel channel, LogLevel level, std::string_view message);

        void KeepLines(u32 count);
        std::vector<std::string> Lines() const;
        u64 Written() const;

    private:
        std::shared_ptr<spdlog::sinks::dist_sink_mt> Fanout = std::make_shared<spdlog::sinks::dist_sink_mt>();
        std::array<std::shared_ptr<spdlog::logger>, static_cast<usize>(Channel::Count)> Loggers;
        std::shared_ptr<spdlog::sinks::sink> File;
        std::shared_ptr<spdlog::sinks::ringbuffer_sink_mt> Kept;
        std::atomic<u64> Count = 0;
        mutable std::mutex FileGuard;
    };

}  // namespace bfrost::detail
