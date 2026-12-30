#include "tooling/package/settings.h"

#include <base/diagnostics/logMacros.h>

#include <algorithm>
#include <cctype>
#include <map>
#include <sstream>

namespace bfrost::tooling
{
    namespace
    {
        using Sections = std::map<std::string, std::map<std::string, std::string>>;

        std::string Name(std::string_view text)
        {
            const std::size_t first = text.find_first_not_of(" \t\r");
            const std::size_t last = text.find_last_not_of(" \t\r");
            std::string name(first == std::string_view::npos ? "" : text.substr(first, last - first + 1));
            std::ranges::transform(name, name.begin(),
                                   [](unsigned char letter) { return static_cast<char>(std::tolower(letter)); });
            return name;
        }

        bool Read(Sections& sections, std::string_view text)
        {
            std::istringstream lines{std::string(text)};
            std::string section;
            u32 number = 1;
            for (std::string line; std::getline(lines, line); ++number)
            {
                const std::string trimmed = Name(line);
                if (trimmed.empty() || trimmed.front() == ';' || trimmed.front() == '#')
                {
                    continue;
                }

                if (trimmed.front() == '[' && trimmed.back() == ']')
                {
                    section = Name(std::string_view(trimmed).substr(1, trimmed.size() - 2));
                    continue;
                }

                const std::size_t equals = line.find('=');
                const std::string key = equals == std::string::npos ? "" : Name(line.substr(0, equals));
                if (section.empty() || key.empty() || trimmed.front() == '[')
                {
                    BFROST_LOG_ERROR(Base, "settings line refused line={}", number);
                    return false;
                }

                sections[section][key] = line.substr(equals + 1);
            }

            return true;
        }
    }  // namespace

    std::optional<std::string> MergeSettings(std::string_view engine, std::string_view game)
    {
        Sections sections;
        if (!Read(sections, engine) || !Read(sections, game))
        {
            return std::nullopt;
        }

        std::string merged;
        for (const auto& [section, keys] : sections)
        {
            merged.append("[").append(section).append("]\n");
            for (const auto& [key, value] : keys)
            {
                merged.append(key).append(" =").append(value).append("\n");
            }
        }

        return merged;
    }

}  // namespace bfrost::tooling
