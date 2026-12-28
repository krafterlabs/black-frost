#pragma once

#include <base/diagnostics/log.h>

#define BFROST_LOG(level, channel, ...)                                                               \
    (((level) >= ::bfrost::COMPILED_LOG_LEVEL && ::bfrost::Log::Instance().IsEnabled(channel, level)) \
         ? ::bfrost::Log::Instance().Write(channel, level, __VA_ARGS__)                               \
         : static_cast<void>(0))

#define BFROST_LOG_TRACE(channel, ...) BFROST_LOG(::bfrost::LogLevel::Trace, ::bfrost::Channel::channel, __VA_ARGS__)
#define BFROST_LOG_INFO(channel, ...) BFROST_LOG(::bfrost::LogLevel::Info, ::bfrost::Channel::channel, __VA_ARGS__)
#define BFROST_LOG_WARN(channel, ...) BFROST_LOG(::bfrost::LogLevel::Warn, ::bfrost::Channel::channel, __VA_ARGS__)
#define BFROST_LOG_ERROR(channel, ...) BFROST_LOG(::bfrost::LogLevel::Error, ::bfrost::Channel::channel, __VA_ARGS__)
#define BFROST_LOG_CRITICAL(channel, ...) \
    BFROST_LOG(::bfrost::LogLevel::Critical, ::bfrost::Channel::channel, __VA_ARGS__)
