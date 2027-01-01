#include "tooling/package/create.h"

#include "tooling/assets/readFile.h"

#include <base/diagnostics/logMacros.h>
#include <base/version.h>

#include <algorithm>
#include <cctype>
#include <format>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

namespace bfrost::tooling
{
    namespace
    {
        constexpr std::size_t NAME_LIMIT = 64;
        constexpr std::string_view TEMPLATE_NAME = "New game";

        std::string GameName(const std::filesystem::path& folder)
        {
            std::string name = folder.filename().string();
            const auto isAllowed = [](unsigned char letter)
            {
                return std::isalnum(letter) != 0;
            };

            if (name.empty() || name.size() > NAME_LIMIT ||
                std::isalpha(static_cast<unsigned char>(name.front())) == 0 || !std::ranges::all_of(name, isAllowed))
            {
                return {};
            }

            name.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(name.front())));
            return name;
        }

        bool IsFree(const std::filesystem::path& folder)
        {
            std::error_code error;
            const std::filesystem::file_status status = std::filesystem::symlink_status(folder, error);
            if (!std::filesystem::exists(status))
            {
                return true;
            }

            return std::filesystem::is_directory(status) && std::filesystem::is_empty(folder, error) && !error;
        }

        bool Write(const std::filesystem::path& path, std::string_view text)
        {
            std::ofstream file(path, std::ios::binary);
            file << text;
            file.close();
            return static_cast<bool>(file);
        }

        bool Rename(const std::filesystem::path& folder, std::string_view name)
        {
            std::error_code error;
            std::vector<std::filesystem::path> files;
            std::filesystem::recursive_directory_iterator entry(folder, error);
            for (; !error && entry != std::filesystem::recursive_directory_iterator{}; entry.increment(error))
            {
                if (entry->is_regular_file(error))
                {
                    files.push_back(entry->path());
                }
            }

            for (const std::filesystem::path& path : files)
            {
                std::optional<std::string> text = ReadFile(path);
                if (!text)
                {
                    return false;
                }

                std::size_t at = text->find(TEMPLATE_NAME);
                if (at == std::string::npos)
                {
                    continue;
                }

                for (; at != std::string::npos; at = text->find(TEMPLATE_NAME, at + name.size()))
                {
                    text->replace(at, TEMPLATE_NAME.size(), name);
                }

                if (!Write(path, *text))
                {
                    return false;
                }
            }

            return !error;
        }
    }  // namespace

    bool Create(const std::filesystem::path& sdk, const std::filesystem::path& folder)
    {
        std::error_code error;
        std::filesystem::path full = std::filesystem::absolute(folder, error).lexically_normal();
        if (!full.has_filename())
        {
            full = full.parent_path();
        }

        const std::string name = GameName(full);
        if (error || name.empty())
        {
            BFROST_LOG_ERROR(Base, "name the folder with letters and digits, starting with a letter folder={}",
                             folder.string());
            return false;
        }

        if (!IsFree(full))
        {
            BFROST_LOG_ERROR(Base, "folder is not empty, nothing was written folder={}", full.string());
            return false;
        }

        const std::filesystem::path source = sdk / "game" / "template";
        if (!std::filesystem::is_directory(source, error))
        {
            BFROST_LOG_ERROR(Base, "the new game template is missing folder={}", source.string());
            return false;
        }

        std::filesystem::create_directories(full, error);
        if (!error)
        {
            std::filesystem::copy(source, full, std::filesystem::copy_options::recursive, error);
        }

        const std::string manifest =
            std::format("{{\n    \"name\": \"{}\",\n    \"engine\": \"{}\"\n}}\n", name, VERSION);
        if (error || !Rename(full, name) || !Write(full / "game.json", manifest))
        {
            BFROST_LOG_ERROR(Base, "project not written folder={}", full.string());
            return false;
        }

        BFROST_LOG_INFO(Base, "project made folder={} name={}", full.string(), name);
        return true;
    }

}  // namespace bfrost::tooling
