#include "tooling/package/package.h"

#include "tooling/assets/cooker.h"
#include "tooling/assets/readFile.h"
#include "tooling/package/check.h"
#include "tooling/package/process.h"
#include "tooling/package/project.h"
#include "tooling/package/settings.h"

#include <base/diagnostics/logMacros.h>

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace bfrost::tooling
{
    namespace
    {
        struct Stamp
        {
        public:
            std::string Name;
            std::string Version;
            std::string Commit;
        };

        std::optional<Stamp> ReadStamp(const std::filesystem::path& path)
        {
            const std::optional<std::string> text = ReadFile(path);
            std::istringstream lines(text.value_or(""));
            Stamp stamp;
            if (!std::getline(lines, stamp.Name) || !std::getline(lines, stamp.Version) ||
                !std::getline(lines, stamp.Commit))
            {
                BFROST_LOG_ERROR(Base, "build stamp not read file={}", path.string());
                return std::nullopt;
            }

            return stamp;
        }

        bool Write(const std::filesystem::path& path, std::string_view text)
        {
            std::ofstream file(path, std::ios::binary);
            file << text;
            file.close();
            if (!file)
            {
                BFROST_LOG_ERROR(Base, "file not written file={}", path.string());
                return false;
            }

            return true;
        }

        bool Copy(const std::filesystem::path& from, const std::filesystem::path& to)
        {
            std::error_code error;
            std::filesystem::copy(from, to, std::filesystem::copy_options::recursive, error);
            if (error)
            {
                BFROST_LOG_ERROR(Base, "file not copied file={} reason={}", from.string(), error.message());
                return false;
            }

            return true;
        }

        bool WriteSettings(const std::filesystem::path& engine, const std::filesystem::path& game,
                           const std::filesystem::path& output)
        {
            std::error_code error;
            const bool hasGameFile = std::filesystem::exists(game, error);
            if (std::filesystem::is_symlink(game, error))
            {
                BFROST_LOG_ERROR(Base, "linked settings refused file={}", game.string());
                return false;
            }

            const std::optional<std::string> base = ReadFile(engine);
            const std::optional<std::string> own = hasGameFile ? ReadFile(game) : std::optional<std::string>("");
            const std::optional<std::string> merged = base && own ? MergeSettings(*base, *own) : std::nullopt;
            if (!merged)
            {
                BFROST_LOG_ERROR(Base, "settings not merged file={}", game.string());
                return false;
            }

            return Write(output, *merged);
        }

        std::string Plist(std::string_view name)
        {
            const std::string text(name);
            return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<plist version=\"1.0\">\n<dict>\n"
                   "<key>CFBundleExecutable</key><string>" +
                   text + "</string>\n<key>CFBundleIdentifier</key><string>local.bfrost." + text +
                   "</string>\n<key>CFBundleName</key><string>" + text +
                   "</string>\n<key>CFBundlePackageType</key><string>APPL</string>\n"
                   "<key>CFBundleIconFile</key><string>blackfrost.icns</string>\n"
                   "<key>NSHighResolutionCapable</key><true/>\n</dict>\n</plist>\n";
        }

        bool CookAssets(const std::filesystem::path& game, const std::filesystem::path& output)
        {
            std::error_code error;
            const std::filesystem::path sources = game / "assetsSrc";
            const std::filesystem::path none = game / "build" / "noAssets";
            std::filesystem::create_directories(none, error);
            return CookPack(std::filesystem::exists(sources, error) ? sources : none, output);
        }

        bool Stage(const std::filesystem::path& engine, const std::filesystem::path& game, const Stamp& stamp,
                   const std::filesystem::path& app)
        {
            const std::filesystem::path contents = app / "Contents";
            const std::filesystem::path resources = contents / "Resources";
            std::error_code error;
            std::filesystem::remove_all(app, error);
            std::filesystem::create_directories(contents / "MacOS", error);
            std::filesystem::create_directories(resources / "config", error);
            if (error)
            {
                BFROST_LOG_ERROR(Base, "stage folder not made reason={}", error.message());
                return false;
            }

            const std::string manifest = "[stamp]\nversion = " + stamp.Version + "\ncommit = " + stamp.Commit +
                                         "\nbuild = dist\nplatform = mac\n";
            return Copy(game / "build" / "dist" / "bin" / stamp.Name, contents / "MacOS" / stamp.Name) &&
                   CookAssets(game, resources / "assets.pack") &&
                   WriteSettings(engine / "config" / "engine.ini", game / "config" / "engine.ini",
                                 resources / "config" / "engine.ini") &&
                   Copy(engine / "licenses", resources / "licenses") &&
                   Copy(engine.parent_path() / "game" / "blackfrost.icns", resources / "blackfrost.icns") &&
                   Write(resources / "manifest.ini", manifest) && Write(contents / "Info.plist", Plist(stamp.Name));
        }

        bool Publish(const std::filesystem::path& staged, const std::filesystem::path& dist, const std::string& name)
        {
            const std::filesystem::path app = dist / (name + ".app");
            std::error_code error;
            std::filesystem::create_directories(dist, error);
            std::filesystem::remove_all(app, error);
            std::filesystem::rename(staged, app, error);
            if (error)
            {
                BFROST_LOG_ERROR(Base, "package not written folder={} reason={}", dist.string(), error.message());
                return false;
            }

#ifndef __APPLE__
            BFROST_LOG_WARN(Base, "no zip outside macOS path={}", app.string());
            return true;
#else
            const std::vector<std::string> zip{"ditto",        "-c",         "-k",
                                               "--keepParent", app.string(), (dist / (name + "-mac.zip")).string()};
            if (!RunProgram(zip))
            {
                return false;
            }

            BFROST_LOG_INFO(Base, "packaged path={}", app.string());
            return true;
#endif
        }
    }  // namespace

    bool Package(const std::filesystem::path& sdk, const std::filesystem::path& game)
    {
        std::error_code error;
        for (const char* folder : {"build", "build/stage", "dist"})
        {
            if (std::filesystem::is_symlink(game / folder, error))
            {
                BFROST_LOG_ERROR(Base, "output folder is a link path={}", (game / folder).string());
                return false;
            }
        }

        if (!Compile(sdk, game, "dist"))
        {
            return false;
        }

        const std::optional<Stamp> stamp = ReadStamp(game / "build" / "dist" / "game.txt");
        if (!stamp)
        {
            return false;
        }

        const std::filesystem::path app = game / "build" / "stage" / (stamp->Name + ".app");
        // NOLINTNEXTLINE(concurrency-mt-unsafe): the tool has one thread and never sets a variable
        const char* home = std::getenv("HOME");
        return Stage(sdk / "dist", game, *stamp, app) &&
               CheckPackage(app, sdk / "dist" / "licenses", home == nullptr ? "" : home) &&
               Publish(app, game / "dist", stamp->Name);
    }

}  // namespace bfrost::tooling
