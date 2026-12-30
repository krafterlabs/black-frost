#pragma once

#include <filesystem>

namespace bfrost::tooling
{

    bool Package(const std::filesystem::path& sdk, const std::filesystem::path& game);

}  // namespace bfrost::tooling
