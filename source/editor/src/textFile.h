#pragma once

#include <base/types.h>

#include <filesystem>
#include <string>
#include <vector>

namespace bfrost::editor
{

    inline constexpr usize TEXT_LIMIT = 256U * 1024U;

    struct TextFile
    {
    public:
        std::vector<std::string> Lines{};
        std::string Problem{};
        bool IsCut = false;
    };

    bool IsTextFile(const std::filesystem::path& file);
    TextFile ReadTextFile(const std::filesystem::path& file);

}  // namespace bfrost::editor
