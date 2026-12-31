#include "logLines.h"

#include "textSearch.h"

#include <cctype>

namespace bfrost::editor
{
    namespace
    {
        constexpr std::string_view PREFIX = "[bfrost::";
        constexpr usize TIME_SIZE = 8;

        Severity SeverityOf(std::string_view name)
        {
            if (name == "ERROR" || name == "CRITICAL")
            {
                return Severity::Error;
            }

            return name == "WARN" ? Severity::Warning : Severity::Info;
        }
    }  // namespace

    LogLine ParseLine(std::string_view text)
    {
        const usize sourceEnd = text.find("] ");
        const usize timeEnd = sourceEnd == std::string_view::npos ? sourceEnd : text.find(": ", sourceEnd);
        const usize levelEnd = timeEnd == std::string_view::npos ? timeEnd : text.find(": ", timeEnd + 2);
        if (!text.starts_with(PREFIX) || levelEnd == std::string_view::npos)
        {
            return {.Message = std::string(text)};
        }

        std::string source{text.substr(PREFIX.size(), sourceEnd - PREFIX.size())};
        for (char& letter : source)
        {
            letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
        }

        return {.Level = SeverityOf(text.substr(timeEnd + 2, levelEnd - timeEnd - 2)),
                .Time = std::string(text.substr(sourceEnd + 2, TIME_SIZE)),
                .Source = std::move(source),
                .Message = std::string(text.substr(levelEnd + 2))};
    }

    bool Passes(const LogLine& line, const LogFilter& filter)
    {
        const bool isShown = line.Level == Severity::Info      ? filter.ShowsInfo
                             : line.Level == Severity::Warning ? filter.ShowsWarnings
                                                               : filter.ShowsErrors;
        return isShown && (Holds(line.Source, filter.Search) || Holds(line.Message, filter.Search));
    }

    LogCounts CountOf(std::span<const LogLine> lines)
    {
        LogCounts counts;
        for (const LogLine& line : lines)
        {
            u32& count = line.Level == Severity::Info      ? counts.Info
                         : line.Level == Severity::Warning ? counts.Warnings
                                                           : counts.Errors;
            ++count;
        }

        return counts;
    }

}  // namespace bfrost::editor
