#include "tooling/package/check.h"

#include "tooling/assets/readFile.h"

#include <base/config/config.h>
#include <base/diagnostics/logMacros.h>
#include <runtime/run.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <system_error>
#include <vector>

namespace bfrost::tooling
{
    namespace
    {
        bool IsPrivate(const std::filesystem::path& path)
        {
            std::string name = path.filename().string();
            std::ranges::transform(name, name.begin(),
                                   [](unsigned char letter) { return static_cast<char>(std::tolower(letter)); });
            return name == "user.ini" || name == "editoruser.ini" || name.starts_with(".env") ||
                   name.ends_with(".pem") || name.ends_with(".key") || name.ends_with(".p12");
        }

        bool CheckFiles(const std::filesystem::path& app, std::string_view home)
        {
            bool isClean = home.size() > 1;
            std::error_code error;
            std::filesystem::recursive_directory_iterator entry(app, error);
            for (; !error && entry != std::filesystem::recursive_directory_iterator{}; entry.increment(error))
            {
                const std::filesystem::path& path = entry->path();
                const bool isLink = entry->is_symlink(error);
                if (isLink || IsPrivate(path))
                {
                    BFROST_LOG_ERROR(Base, "package holds a link or a private file file={}", path.string());
                    isClean = false;
                }
                else if (entry->is_regular_file(error))
                {
                    const std::optional<std::string> bytes = ReadFile(path);
                    if (!bytes || bytes->find(home) != std::string::npos)
                    {
                        BFROST_LOG_ERROR(Base, "package file has a path from the home folder file={}", path.string());
                        isClean = false;
                    }
                }
            }

            return isClean && !error;
        }

        bool CheckLicences(const std::filesystem::path& staged, const std::filesystem::path& licences)
        {
            std::error_code error;
            u32 count = 0;
            bool isComplete = true;
            std::filesystem::directory_iterator entry(licences, error);
            for (; !error && entry != std::filesystem::directory_iterator{}; entry.increment(error))
            {
                const std::filesystem::path name = entry->path().filename();
                if (!std::filesystem::is_regular_file(staged / name, error))
                {
                    BFROST_LOG_ERROR(Base, "package lacks a licence name={}", name.string());
                    isComplete = false;
                }

                error.clear();
                ++count;
            }

            if (count == 0)
            {
                BFROST_LOG_ERROR(Base, "the engine package lists no licence folder={}", licences.string());
            }

            return isComplete && count > 0;
        }

        std::optional<std::string> ReadProgram(const std::filesystem::path& folder)
        {
            std::error_code error;
            std::vector<std::filesystem::path> programs;
            std::filesystem::directory_iterator entry(folder, error);
            for (; !error && entry != std::filesystem::directory_iterator{}; entry.increment(error))
            {
                programs.push_back(entry->path());
            }

            return programs.size() == 1 ? ReadFile(programs.front()) : std::nullopt;
        }

        bool CheckProgram(const std::filesystem::path& app)
        {
            const std::optional<std::string> program = ReadProgram(app / "Contents" / "MacOS");
            if (!program || program->find(runtime::SPLASH_MARKER) == std::string::npos)
            {
                BFROST_LOG_ERROR(Base, "package has no program with the splash");
                return false;
            }

            Config manifest;
            const std::optional<std::string> text = ReadFile(app / "Contents" / "Resources" / "manifest.ini");
            const bool isRead = text && manifest.LoadText(*text);
            const std::string version = manifest.Find("stamp", "version").value_or("");
            const std::string commit = manifest.Find("stamp", "commit").value_or("");
            const std::string build = manifest.Find("stamp", "build").value_or("");
            const std::string platform = manifest.Find("stamp", "platform").value_or("");
            if (!isRead || version.empty() || commit.empty() || build != "dist" || platform.empty() ||
                program->find(commit) == std::string::npos)
            {
                BFROST_LOG_ERROR(Base, "package has no version stamp that matches its program");
                return false;
            }

            return true;
        }
    }  // namespace

    bool CheckPackage(const std::filesystem::path& app, const std::filesystem::path& licenses, std::string_view home)
    {
        const bool isClean = CheckFiles(app, home);
        const bool isLicensed = CheckLicences(app / "Contents" / "Resources" / "licenses", licenses);
        const bool isStamped = CheckProgram(app);
        return isClean && isLicensed && isStamped;
    }

}  // namespace bfrost::tooling
