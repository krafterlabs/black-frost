#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace bfrost::tooling
{

    std::optional<std::string> MergeSettings(std::string_view engine, std::string_view game);

}  // namespace bfrost::tooling
