#pragma once

#include <base/diagnostics/log.h>

#include <spdlog/sinks/dist_sink.h>
#include <spdlog/spdlog.h>

#include <array>
#include <memory>
#include <mutex>
#include <string_view>

namespace bfrost::detail {

    class LogSinks {
    public:
        LogSinks();

        [[nodiscard]] bool OpenFile(std::string_view path, FileRotation rotation);

        void Write(Channel channel, LogLevel level, std::string_view message);

    private:
        std::shared_ptr<spdlog::sinks::dist_sink_mt> Fanout = std::make_shared<spdlog::sinks::dist_sink_mt>();
        std::array<std::shared_ptr<spdlog::logger>, static_cast<usize>(Channel::Count)> Loggers;
        std::shared_ptr<spdlog::sinks::sink> File;
        std::mutex FileGuard;
    };

}  // namespace bfrost::detail
