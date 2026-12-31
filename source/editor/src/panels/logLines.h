#pragma once

#include <base/types.h>

#include <span>
#include <string>
#include <string_view>

namespace bfrost::editor
{

    enum class Severity : u8
    {
        Info,
        Warning,
        Error
    };

    struct LogLine
    {
    public:
        Severity Level = Severity::Info;
        std::string Time{};
        std::string Source{};
        std::string Message{};
    };

    struct LogFilter
    {
    public:
        bool ShowsInfo = true;
        bool ShowsWarnings = true;
        bool ShowsErrors = true;
        std::string_view Search{};
    };

    struct LogCounts
    {
    public:
        u32 Info = 0;
        u32 Warnings = 0;
        u32 Errors = 0;
    };

    LogLine ParseLine(std::string_view text);
    bool Passes(const LogLine& line, const LogFilter& filter);
    LogCounts CountOf(std::span<const LogLine> lines);

}  // namespace bfrost::editor
