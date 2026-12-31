#include <base/diagnostics/log.h>
#include <runtime/run.h>

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace
{
    std::string Read(const std::string& path)
    {
        std::ifstream file(path);
        return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }

    TEST_CASE("RuntimeProgramInAnAppBundleReadsFromItsResources")
    {
        const std::filesystem::path folder = "/games/Game.app/Contents/MacOS";

        const std::filesystem::path resources = bfrost::runtime::ResourceFolder(folder);

        CHECK(resources == "/games/Game.app/Contents/Resources");
    }

    TEST_CASE("RuntimeProgramOutsideAnAppBundleStaysWhereItIs")
    {
        for (const std::filesystem::path folder : {"/games/build/bin", "/games/MacOS", ""})
        {
            const std::filesystem::path resources = bfrost::runtime::ResourceFolder(folder);

            CHECK(resources.empty());
        }
    }

    TEST_CASE("RuntimeWindowSizeComesFromTheSettings")
    {
        bfrost::Config settings;
        settings.LoadText("[window]\nwidth = 800\nheight = 600\n");

        const bfrost::platform::WindowDesc desc = bfrost::runtime::ReadWindow(settings, "Game");

        CHECK(desc.Title == "Game");
        CHECK(desc.Size.Width == 800);
        CHECK(desc.Size.Height == 600);
    }

    TEST_CASE("RuntimeWindowSizeThatIsNotANumberKeepsTheDefault")
    {
        bfrost::Config settings;
        settings.LoadText("[window]\nwidth = wide\nheight = 0\n");

        const bfrost::platform::WindowDesc desc = bfrost::runtime::ReadWindow(settings, "Game");

        CHECK(desc.Size.Width == bfrost::platform::WindowDesc{}.Size.Width);
        CHECK(desc.Size.Height == bfrost::platform::WindowDesc{}.Size.Height);
    }

    TEST_CASE("RuntimeFramePacingComesFromTheSettings")
    {
        bfrost::Config settings;
        settings.LoadText("[window]\nfps = 0\nvsync = true\n");

        const bfrost::platform::WindowDesc desc = bfrost::runtime::ReadWindow(settings, "Game");

        CHECK(desc.FrameRate == 0);
        CHECK(desc.VSync);
    }

    TEST_CASE("RuntimeWindowFollowsTheScreenByDefault")
    {
        const bfrost::Config settings;

        const bfrost::platform::WindowDesc desc = bfrost::runtime::ReadWindow(settings, "Game");

        CHECK(desc.FrameRate == 0);
        CHECK(desc.VSync);
    }

    TEST_CASE("RuntimeWindowGraphicsSwitchesAreOnByDefault")
    {
        const bfrost::Config settings;

        const bfrost::platform::WindowDesc desc = bfrost::runtime::ReadWindow(settings, "Game");

        CHECK(desc.AntiAliasing);
        CHECK(desc.HighDpi);
    }

    TEST_CASE("RuntimeWindowGraphicsSwitchesComeFromTheSettings")
    {
        bfrost::Config settings;
        settings.LoadText("[window]\nantiAliasing = false\nhighDpi = false\n");

        const bfrost::platform::WindowDesc desc = bfrost::runtime::ReadWindow(settings, "Game");

        CHECK_FALSE(desc.AntiAliasing);
        CHECK_FALSE(desc.HighDpi);
    }

    TEST_CASE("RuntimeWindowSizeAtTheLimitIsAcceptedAndOnePastItIsRefused")
    {
        bfrost::Config settings;
        settings.LoadText("[window]\nwidth = 16384\nheight = 16385\n");

        const bfrost::platform::WindowDesc desc = bfrost::runtime::ReadWindow(settings, "Game");

        CHECK(desc.Size.Width == 16'384);
        CHECK(desc.Size.Height == bfrost::platform::WindowDesc{}.Size.Height);
    }

    TEST_CASE("RuntimeFrameRateThatWouldTurnNegativeKeepsTheDefault")
    {
        bfrost::Config settings;
        settings.LoadText("[window]\nfps = 4294967295\n");

        const bfrost::platform::WindowDesc desc = bfrost::runtime::ReadWindow(settings, "Game");

        CHECK(desc.FrameRate == bfrost::platform::WindowDesc{}.FrameRate);
    }

    TEST_CASE("RuntimeSettingOutOfRangeWarnsOnTheEngineChannel")
    {
        std::filesystem::remove_all("runTest");
        REQUIRE(bfrost::Log::Instance().OpenFile("runTest/warnings.log"));
        bfrost::Config settings;
        settings.LoadText("[window]\nwidth = 0\n");

        bfrost::runtime::ReadWindow(settings, "Game");

        CHECK(Read("runTest/warnings.log").find("[bfrost::engine] ") != std::string::npos);
    }

    TEST_CASE("RuntimeMaxFrameSecondsComesFromTheSettings")
    {
        bfrost::Config settings;
        settings.LoadText("[time]\nmaxFrameSeconds = 0.25\n");

        const bfrost::f32 seconds = bfrost::runtime::ReadMaxFrameSeconds(settings);

        CHECK(seconds == doctest::Approx(0.25));
    }

    TEST_CASE("RuntimeMaxFrameSecondsBelowTheRangeIsRaisedToIt")
    {
        bfrost::Config settings;
        settings.LoadText("[time]\nmaxFrameSeconds = 0\n");

        const bfrost::f32 seconds = bfrost::runtime::ReadMaxFrameSeconds(settings);

        CHECK(seconds == doctest::Approx(0.001));
    }

    TEST_CASE("RuntimeDebugStyleWithNoSettingsIsDarkAtNormalScale")
    {
        const bfrost::Config settings;

        const bfrost::application::DebugStyle style = bfrost::runtime::ReadDebugStyle(settings);

        CHECK(style.Scale == doctest::Approx(1.0));
        CHECK(style.Theme == bfrost::application::DebugTheme::Dark);
    }

    TEST_CASE("RuntimeDebugStyleComesFromTheSettings")
    {
        bfrost::Config settings;
        settings.LoadText("[tools]\nuiScale = 2\ntheme = light\n");

        const bfrost::application::DebugStyle style = bfrost::runtime::ReadDebugStyle(settings);

        CHECK(style.Scale == doctest::Approx(2.0));
        CHECK(style.Theme == bfrost::application::DebugTheme::Light);
    }

    TEST_CASE("RuntimeDebugStyleOutOfRangeIsBroughtInside")
    {
        bfrost::Config settings;
        settings.LoadText("[tools]\nuiScale = 99\ntheme = neon\n");

        const bfrost::application::DebugStyle style = bfrost::runtime::ReadDebugStyle(settings);

        CHECK(style.Scale == doctest::Approx(4.0));
        CHECK(style.Theme == bfrost::application::DebugTheme::Dark);
    }
}  // namespace
