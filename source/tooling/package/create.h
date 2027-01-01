#pragma once

#include <filesystem>

namespace bfrost::tooling
{

    bool Create(const std::filesystem::path& sdk, const std::filesystem::path& folder);

}  // namespace bfrost::tooling
