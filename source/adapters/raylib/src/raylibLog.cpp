#include "raylibLog.h"

#include <base/diagnostics/logMacros.h>

#include <raylib.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <string>

namespace bfrost::raylib
{
    namespace
    {
        LogLevel ToEngineLevel(int level)
        {
            if (level >= LOG_FATAL)
            {
                return LogLevel::Critical;
            }

            if (level >= LOG_ERROR)
            {
                return LogLevel::Error;
            }

            return level >= LOG_WARNING ? LogLevel::Warn : LogLevel::Trace;
        }

        void Forward(int level, const char* format, va_list arguments)
        {
            va_list measured;  // NOLINT(cppcoreguidelines-init-variables)
            va_copy(measured, arguments);
            const int length = std::max(std::vsnprintf(nullptr, 0, format, measured), 0);
            va_end(measured);
            std::string text(static_cast<usize>(length), '\0');
            std::vsnprintf(text.data(), text.size() + 1, format, arguments);
            BFROST_LOG(ToEngineLevel(level), Channel::Engine, "{}", text);
        }
    }  // namespace

    void UseEngineLog()
    {
        SetTraceLogCallback(Forward);
    }

}  // namespace bfrost::raylib
