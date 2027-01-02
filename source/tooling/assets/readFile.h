#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace bfrost::tooling
{

    std::optional<std::string> ReadFile(const std::filesystem::path& path);
    bool IsPrivate(const std::filesystem::path& path);

}  // namespace bfrost::tooling
