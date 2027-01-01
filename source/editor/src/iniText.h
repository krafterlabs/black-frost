#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace bfrost::editor
{

    struct IniValue
    {
    public:
        std::string_view Section;
        std::string_view Key;
        std::optional<std::string> Value;
    };

    std::string RewriteIni(std::string_view text, std::span<const IniValue> values);

}  // namespace bfrost::editor
