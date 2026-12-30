#pragma once

#include <filesystem>
#include <string_view>

namespace bfrost::tooling
{

    bool CheckPackage(const std::filesystem::path& app, const std::filesystem::path& licenses, std::string_view home);

}  // namespace bfrost::tooling
