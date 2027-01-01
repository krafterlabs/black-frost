#include "problems.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <memory>
#include <system_error>

namespace bfrost::editor
{
    namespace
    {
        struct Kind
        {
        public:
            std::string_view Marker;
            bool IsError;
        };

        constexpr std::array<Kind, 3> KINDS{{{": fatal error: ", true}, {": error: ", true}, {": warning: ", false}}};

        bool TakeNumber(std::string_view& place, u32& number)
        {
            const usize colon = place.rfind(':');
            if (colon == std::string_view::npos)
            {
                return false;
            }

            const std::string_view digits = place.substr(colon + 1);
            const char* const end = std::to_address(digits.end());
            const auto [stop, failed] = std::from_chars(std::to_address(digits.begin()), end, number);
            if (digits.empty() || failed != std::errc{} || stop != end)
            {
                return false;
            }

            place = place.substr(0, colon);
            return true;
        }

        void Replace(std::string& text, std::string_view name, std::string_view value)
        {
            for (usize at = text.find(name); at != std::string::npos; at = text.find(name, at + value.size()))
            {
                text.replace(at, name.size(), value);
            }
        }
    }  // namespace

    std::optional<Problem> ParseProblem(std::string_view line)
    {
        for (const Kind& kind : KINDS)
        {
            const usize marker = line.find(kind.Marker);
            if (marker == std::string_view::npos)
            {
                continue;
            }

            std::string_view place = line.substr(0, marker);
            u32 last = 0;
            u32 first = 0;
            if (!TakeNumber(place, last))
            {
                return std::nullopt;
            }

            const u32 number = TakeNumber(place, first) ? first : last;
            if (place.empty())
            {
                return std::nullopt;
            }

            return Problem{.File = std::string(place),
                           .Line = number,
                           .IsError = kind.IsError,
                           .Message = std::string(line.substr(marker + kind.Marker.size()))};
        }

        return std::nullopt;
    }

    std::vector<std::string> CodeCommand(const CodeProgram& code, const std::filesystem::path& file, u32 line)
    {
        std::error_code unreadable;
        if (code.Program.empty() || !file.is_absolute() || !std::filesystem::exists(file, unreadable))
        {
            return {};
        }

        std::vector<std::string> command{code.Program};
        if (std::filesystem::is_directory(file, unreadable))
        {
            command.push_back(file.string());
            return command;
        }

        std::string_view rest = code.Arguments;
        while (!rest.empty())
        {
            const usize space = rest.find(' ');
            std::string argument(rest.substr(0, space));
            rest.remove_prefix(space == std::string_view::npos ? rest.size() : space + 1);
            if (argument.empty())
            {
                continue;
            }

            Replace(argument, "{line}", std::to_string(line));
            Replace(argument, "{file}", file.string());
            command.push_back(std::move(argument));
        }

        return command;
    }

}  // namespace bfrost::editor
