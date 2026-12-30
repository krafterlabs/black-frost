#pragma once

#include <filesystem>
#include <string_view>

namespace bfrost::tooling
{

    bool Compile(const std::filesystem::path& sdk, const std::filesystem::path& game, std::string_view kind);
    bool Test(const std::filesystem::path& sdk, const std::filesystem::path& game, std::string_view kind);

}  // namespace bfrost::tooling
