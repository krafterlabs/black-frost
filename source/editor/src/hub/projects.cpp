#include "projects.h"

#include <algorithm>
#include <cctype>
#include <system_error>

namespace bfrost::editor
{
    namespace
    {
        constexpr usize NAME_LIMIT = 64;

        bool IsLetter(char letter)
        {
            return (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z');
        }

        bool IsName(std::string_view name)
        {
            const auto isAllowed = [](char letter)
            {
                return IsLetter(letter) || (letter >= '0' && letter <= '9');
            };

            return !name.empty() && name.size() <= NAME_LIMIT && IsLetter(name.front()) &&
                   std::ranges::all_of(name, isAllowed);
        }

        bool HasManifest(const std::filesystem::path& folder)
        {
            std::error_code unreadable;
            return std::filesystem::is_regular_file(folder / "game.json", unreadable);
        }
    }  // namespace

    std::vector<ProjectEntry> ListProjects(const std::filesystem::path& root)
    {
        std::vector<ProjectEntry> projects;
        std::error_code unreadable;
        for (const std::filesystem::directory_entry& entry :
             std::filesystem::directory_iterator(root / "games", unreadable))
        {
            if (HasManifest(entry.path()))
            {
                projects.push_back({entry.path(), entry.path().filename().string()});
            }
        }

        std::ranges::sort(projects, {}, &ProjectEntry::Name);
        return projects;
    }

    NewCommand NewProject(const std::filesystem::path& root, std::string_view name)
    {
        if (!IsName(name))
        {
            return {.Problem = "Use letters and digits, starting with a letter."};
        }

        std::string folderName(name);
        folderName.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(folderName.front())));
        const std::filesystem::path folder = root / "games" / folderName;
        std::error_code failed;
        if (std::filesystem::exists(std::filesystem::symlink_status(folder, failed)))
        {
            return {.Problem = "A folder with that name is already there."};
        }

        return {.Words = {(root / "build" / "sdk" / "bin" / "bfrostTool").string(), "new", folder.string()}};
    }

    std::vector<std::string> OpenCommand(const std::filesystem::path& root, const std::filesystem::path& folder)
    {
        return {(root / "bfrost").string(), "edit", folder.string()};
    }

    std::string WhyNotTrash(const std::filesystem::path& root, const std::filesystem::path& folder,
                            std::string_view typed)
    {
        std::error_code failed;
        const std::filesystem::path games = std::filesystem::canonical(root / "games", failed);
        if (failed || std::filesystem::is_symlink(folder, failed) || failed)
        {
            return "Links and missing folders are not removed.";
        }

        const std::filesystem::path full = std::filesystem::canonical(folder, failed);
        if (failed || full.parent_path() != games)
        {
            return "Only a folder directly inside games/ can be removed.";
        }

        if (!HasManifest(full))
        {
            return "This folder has no game.json.";
        }

        return typed == full.filename().string() ? "" : "Type the folder name to confirm.";
    }

}  // namespace bfrost::editor
