#include "tooling/package/check.h"

#include <runtime/run.h>

#include <doctest/doctest.h>

#include <fstream>
#include <string>

namespace
{
    constexpr std::string_view HOME = "/Users/someone";
    constexpr std::string_view MANIFEST = "[stamp]\nversion = 0.1.0\ncommit = abc123\nbuild = dist\nplatform = mac\n";

    class Package
    {
    public:
        Package() : Root(std::filesystem::temp_directory_path() / "bfrostCheckTest")
        {
            std::filesystem::remove_all(Root);
            Write("licenses/raylib.txt", "licence");
            Write("app/Contents/Resources/licenses/raylib.txt", "licence");
            Write("app/Contents/Resources/manifest.ini", MANIFEST);
            Write("app/Contents/MacOS/game", Program());
        }

        static std::string Program()
        {
            return "code abc123 " + std::string(bfrost::runtime::SPLASH_MARKER) + " code";
        }

        void Write(std::string_view name, std::string_view text) const
        {
            std::filesystem::create_directories((Root / name).parent_path());
            std::ofstream(Root / name, std::ios::binary) << text;
        }

        bool Check() const
        {
            return bfrost::tooling::CheckPackage(Root / "app", Root / "licenses", HOME);
        }

    public:
        std::filesystem::path Root;
    };

    TEST_CASE("CheckCompletePackagePasses")
    {
        const Package package;

        const bool isAccepted = package.Check();

        CHECK(isAccepted);
    }

    TEST_CASE("CheckPrivateFilesAreRefused")
    {
        for (const std::string_view name :
             {"user.ini", "editorUser.ini", ".env", ".env.local", "signing.pem", "ID.KEY", "cert.p12"})
        {
            const Package package;
            package.Write("app/Contents/Resources/config/" + std::string(name), "x");

            const bool isAccepted = package.Check();

            CHECK_MESSAGE(!isAccepted, name);
        }
    }

    TEST_CASE("CheckPathFromTheHomeFolderIsRefused")
    {
        const Package package;
        package.Write("app/Contents/Resources/note", "built in /Users/someone/game");

        const bool isAccepted = package.Check();

        CHECK_FALSE(isAccepted);
    }

    TEST_CASE("CheckLinkIsRefused")
    {
        const Package package;
        std::filesystem::create_symlink(package.Root / "licenses", package.Root / "app/Contents/Resources/link");

        const bool isAccepted = package.Check();

        CHECK_FALSE(isAccepted);
    }

    TEST_CASE("CheckMissingLicenceIsRefused")
    {
        const Package package;
        std::filesystem::remove(package.Root / "app/Contents/Resources/licenses/raylib.txt");

        const bool isAccepted = package.Check();

        CHECK_FALSE(isAccepted);
    }

    TEST_CASE("CheckNoLicenceListIsRefused")
    {
        const Package package;
        std::filesystem::remove_all(package.Root / "licenses");

        const bool isAccepted = package.Check();

        CHECK_FALSE(isAccepted);
    }

    TEST_CASE("CheckBadVersionStampIsRefused")
    {
        const std::string_view stamps[]{"", "[stamp]\nversion = 0.1.0\nbuild = dist\nplatform = mac\n",
                                        "[stamp]\nversion = 0.1.0\ncommit = abc123\nbuild = debug\nplatform = mac\n",
                                        "[stamp]\nversion = 0.1.0\ncommit = other\nbuild = dist\nplatform = mac\n"};

        for (const std::string_view stamp : stamps)
        {
            const Package package;
            package.Write("app/Contents/Resources/manifest.ini", stamp);

            const bool isAccepted = package.Check();

            CHECK_MESSAGE(!isAccepted, stamp);
        }
    }

    TEST_CASE("CheckProgramWithoutTheSplashIsRefused")
    {
        const Package package;
        package.Write("app/Contents/MacOS/game", "code abc123 code");

        const bool isAccepted = package.Check();

        CHECK_FALSE(isAccepted);
    }

    TEST_CASE("CheckMissingProgramIsRefused")
    {
        const Package package;
        std::filesystem::remove(package.Root / "app/Contents/MacOS/game");

        const bool isAccepted = package.Check();

        CHECK_FALSE(isAccepted);
    }
}  // namespace
