#pragma once

#include <base/types.h>

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace bfrost::editor
{

    struct Problem
    {
    public:
        std::string File{};
        u32 Line = 1;
        bool IsError = true;
        std::string Message{};
    };

    struct CodeProgram
    {
    public:
        std::string Program{};
        std::string Arguments = "{file}";
    };

    std::optional<Problem> ParseProblem(std::string_view line);
    std::vector<std::string> CodeCommand(const CodeProgram& code, const std::filesystem::path& file, u32 line);

}  // namespace bfrost::editor
