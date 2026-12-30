#pragma once

#include <filesystem>

namespace bfrost::tooling
{

    bool CookPack(const std::filesystem::path& sources, const std::filesystem::path& output);

}  // namespace bfrost::tooling
