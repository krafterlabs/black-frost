#include "iniText.h"

#include <base/types.h>

#include <algorithm>
#include <format>
#include <vector>

namespace bfrost::editor
{
    namespace
    {
        constexpr std::string_view SPACES = " \t\r";

        std::string_view Trimmed(std::string_view text)
        {
            const usize first = text.find_first_not_of(SPACES);
            if (first == std::string_view::npos)
            {
                return {};
            }

            return text.substr(first, text.find_last_not_of(SPACES) - first + 1);
        }

        bool IsSame(std::string_view left, std::string_view right)
        {
            const auto lower = [](char letter)
            {
                return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
            };

            return std::ranges::equal(left, right, {}, lower, lower);
        }

        std::string_view SectionOf(std::string_view line)
        {
            const std::string_view inside = Trimmed(line);
            const usize end = inside.find(']');
            return inside.starts_with('[') && end != std::string_view::npos ? inside.substr(1, end - 1)
                                                                            : std::string_view{};
        }

        bool IsReplaced(std::string_view line, std::string_view section, std::span<const IniValue> values)
        {
            const usize end = line.find_first_of("=:");
            if (end == std::string_view::npos)
            {
                return false;
            }

            const std::string_view key = Trimmed(line.substr(0, end));
            return std::ranges::any_of(values, [&](const IniValue& value)
                                       { return IsSame(value.Section, section) && IsSame(value.Key, key); });
        }

        std::vector<std::string> KeptLines(std::string_view text, std::span<const IniValue> values)
        {
            std::vector<std::string> lines;
            std::string_view section;
            bool isDropping = false;
            while (!text.empty())
            {
                const usize end = text.find('\n');
                const std::string_view line = text.substr(0, end);
                text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
                const bool isContinuation =
                    isDropping && !Trimmed(line).empty() && SPACES.find(line.front()) != std::string_view::npos;
                section = SectionOf(line).empty() ? section : SectionOf(line);
                isDropping = isContinuation || IsReplaced(line, section, values);
                if (!isDropping)
                {
                    lines.emplace_back(line);
                }
            }

            return lines;
        }
    }  // namespace

    std::string RewriteIni(std::string_view text, std::span<const IniValue> values)
    {
        std::vector<std::string> lines = KeptLines(text, values);
        for (const IniValue& value : values)
        {
            if (!value.Value)
            {
                continue;
            }

            auto at = std::ranges::find_if(lines, [&](const std::string& line)
                                           { return IsSame(SectionOf(line), value.Section); });
            if (at == lines.end())
            {
                lines.push_back(std::format("[{}]", value.Section));
                at = lines.end() - 1;
            }

            auto end =
                std::find_if(at + 1, lines.end(), [](const std::string& line) { return !SectionOf(line).empty(); });
            lines.insert(end, std::format("{} = {}", value.Key, *value.Value));
        }

        std::string written;
        for (const std::string& line : lines)
        {
            written += line;
            written += '\n';
        }

        return written;
    }

}  // namespace bfrost::editor
