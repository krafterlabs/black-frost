#pragma once

#include <base/types.h>

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace bfrost::editor
{

    struct ProjectEntry
    {
    public:
        std::filesystem::path Folder{};
        std::string Name{};
    };

    struct NewCommand
    {
    public:
        std::string Problem{};
        std::vector<std::string> Words{};
    };

    std::vector<ProjectEntry> ListProjects(const std::filesystem::path& root);
    NewCommand NewProject(const std::filesystem::path& root, std::string_view name);
    std::vector<std::string> OpenCommand(const std::filesystem::path& root, const std::filesystem::path& folder);
    std::string WhyNotTrash(const std::filesystem::path& root, const std::filesystem::path& folder,
                            std::string_view typed);

}  // namespace bfrost::editor
