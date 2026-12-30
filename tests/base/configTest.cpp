#include <base/config/engineSettings.h>
#include <base/diagnostics/logMacros.h>

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace
{

    void Write(const std::string& path, const char* text)
    {
        std::filesystem::create_directories(std::filesystem::path(path).parent_path());
        std::ofstream(path, std::ios::trunc) << text;
    }

    std::string Read(const std::string& path)
    {
        std::ifstream file(path);
        return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }

    TEST_CASE("LoadEngineSettingsUserFileOverridesEngineFile")
    {
        Write("configTest/override/engine.ini", "[log]\nfile =\n[logLevels]\nbase = warn\ngame = info\n");
        Write("configTest/override/user.ini", "[logLevels]\ngame = trace\n");
        bfrost::Config settings;

        const bool isLoaded = bfrost::LoadEngineSettings(settings, "configTest/override");

        CHECK_MESSAGE((isLoaded), "engine settings load");
        CHECK_MESSAGE((settings.Find("logLevels", "base") == "warn"), "value from engine.ini");
        CHECK_MESSAGE((settings.Find("logLevels", "game") == "trace"), "user.ini overrides engine.ini");
    }

    TEST_CASE("LoadAnIndentedLineIsItsOwnKey")
    {
        Write("configTest/indented/engine.ini", "[window]\nwidth = 800\n  height = 600\n");
        bfrost::Config settings;

        const bool isLoaded = settings.Load("configTest/indented/engine.ini");

        CHECK(isLoaded);
        CHECK(settings.Find("window", "width") == "800");
        CHECK(settings.Find("window", "height") == "600");
    }

    TEST_CASE("ApplyLogSettingsLevelInFileSetsChannelLevel")
    {
        bfrost::Config settings;
        settings.LoadText("[logLevels]\nbase = warn\ngame = trace\n");

        bfrost::ApplyLogSettings(settings);

        const bfrost::Log& log = bfrost::Log::Instance();
        CHECK_MESSAGE((log.IsEnabled(bfrost::Channel::Game, bfrost::LogLevel::Trace)), "level applied to game");
        CHECK_MESSAGE((!log.IsEnabled(bfrost::Channel::Base, bfrost::LogLevel::Info)), "level applied to base");
    }

    TEST_CASE("FindAbsentKeyReturnsNothing")
    {
        const bfrost::Config settings;

        const auto value = settings.Find("log", "missing");

        CHECK_MESSAGE((!value), "absent key");
    }

    TEST_CASE("LoadAbsentFileFails")
    {
        bfrost::Config settings;

        const bool isLoaded = settings.Load("configTest/absent.ini");

        CHECK_MESSAGE((!isLoaded), "absent file");
    }

    TEST_CASE("LoadMalformedLineFails")
    {
        Write("configTest/bad.ini", "[log]\nnot a setting\n");
        bfrost::Config settings;

        const bool isLoaded = settings.Load("configTest/bad.ini");

        CHECK_MESSAGE((!isLoaded), "malformed line");
    }

    TEST_CASE("ReadPresentValuesGivesThem")
    {
        bfrost::Config settings;
        settings.LoadText("[a]\ncount = 7\namount = 0.5\non = true\n");

        const bfrost::u32 count = settings.ReadU32("a", "count", 1);
        const bfrost::f32 amount = settings.ReadF32("a", "amount", 1.0F);
        const bool isOn = settings.ReadBool("a", "on", false);

        CHECK(count == 7);
        CHECK(amount == 0.5F);
        CHECK(isOn);
    }

    TEST_CASE("ReadBrokenValuesGivesTheFallbacks")
    {
        bfrost::Config settings;
        settings.LoadText("[a]\ncount = -7\namount = half\non = maybe\n");

        const bfrost::u32 count = settings.ReadU32("a", "count", 1);
        const bfrost::f32 amount = settings.ReadF32("a", "amount", 1.0F);
        const bool isOn = settings.ReadBool("a", "on", false);

        CHECK(count == 1);
        CHECK(amount == 1.0F);
        CHECK_FALSE(isOn);
    }

    TEST_CASE("ApplyLogSettingsFileSizeAndCountRotateTheFile")
    {
        std::filesystem::remove_all("configTest/rotate");
        bfrost::Config settings;
        settings.LoadText(
            "[log]\nfile = configTest/rotate/game.log\nfileMegabytes = 1\nfileCount = 1\n[logLevels]\ngame = warn\n");
        const std::string message(600'000, 'x');

        bfrost::ApplyLogSettings(settings);
        BFROST_LOG_WARN(Game, "{}", message);
        BFROST_LOG_WARN(Game, "{}", message);

        CHECK(std::filesystem::exists("configTest/rotate/game.1.log"));
    }

    TEST_CASE("ApplyLogSettingsBlockedRotationKeepsLogging")
    {
        std::filesystem::remove_all("configTest/blocked");
        std::filesystem::create_directories("configTest/blocked/game.1.log/held");
        bfrost::Config settings;
        settings.LoadText(
            "[log]\nfile = configTest/blocked/game.log\nfileMegabytes = 1\nfileCount = 1\n[logLevels]\ngame = warn\n");
        const std::string message(600'000, 'x');
        bfrost::ApplyLogSettings(settings);
        BFROST_LOG_WARN(Game, "{}", message);

        BFROST_LOG_WARN(Game, "{}", message);

        const bool isRestarted = std::filesystem::file_size("configTest/blocked/game.log") < 1'048'576;
        CHECK(isRestarted);
    }

    TEST_CASE("ApplyLogSettingsEveryChannelNameSetsItsChannel")
    {
        bfrost::Config settings;
        std::string text = "[logLevels]\n";
        for (const std::string_view name : bfrost::CHANNEL_NAMES)
        {
            text += std::string(name) + " = critical\n";
        }

        settings.LoadText(text);

        bfrost::ApplyLogSettings(settings);

        const bfrost::Log& log = bfrost::Log::Instance();
        for (bfrost::usize index = 0; index < bfrost::CHANNEL_NAMES.size(); ++index)
        {
            const auto channel = static_cast<bfrost::Channel>(index);
            CHECK_FALSE(log.IsEnabled(channel, bfrost::LogLevel::Warn));
        }
    }

    TEST_CASE("LoadTextLaterTextWinsOnlyForItsKeys")
    {
        bfrost::Config settings;
        settings.LoadText("[a]\nkey = 1\n[b]\nkey = 2\n");

        settings.LoadText("[a]\nkey = 3\n");

        CHECK(settings.Find("a", "key") == "3");
        CHECK(settings.Find("b", "key") == "2");
    }

    TEST_CASE("ReadU32AcceptsTheLargestValueAndRefusesMore")
    {
        bfrost::Config settings;
        settings.LoadText("[a]\nmost = 4294967295\nover = 4294967296\ntail = x7\n");

        const bfrost::u32 most = settings.ReadU32("a", "most", 1);
        const bfrost::u32 over = settings.ReadU32("a", "over", 1);
        const bfrost::u32 tail = settings.ReadU32("a", "tail", 1);

        CHECK(most == 4'294'967'295U);
        CHECK(over == 1);
        CHECK(tail == 1);
    }

    TEST_CASE("ReadF32RefusesValuesThatAreNotFinite")
    {
        bfrost::Config settings;
        settings.LoadText("[a]\nendless = inf\nunknown = nan\nempty = \n");

        const bfrost::f32 endless = settings.ReadF32("a", "endless", 1.0F);
        const bfrost::f32 unknown = settings.ReadF32("a", "unknown", 1.0F);
        const bfrost::f32 empty = settings.ReadF32("a", "empty", 1.0F);

        CHECK(endless == 1.0F);
        CHECK(unknown == 1.0F);
        CHECK(empty == 1.0F);
    }

    TEST_CASE("ReadAbsentKeyGivesTheFallback")
    {
        const bfrost::Config settings;

        const bfrost::u32 count = settings.ReadU32("a", "count", 3);
        const bfrost::f32 amount = settings.ReadF32("a", "amount", 0.5F);
        const bool isOn = settings.ReadBool("a", "on", true);

        CHECK(count == 3);
        CHECK(amount == 0.5F);
        CHECK(isOn);
    }

    TEST_CASE("ApplyLogSettingsUnknownLevelKeepsTheLevel")
    {
        bfrost::Log& log = bfrost::Log::Instance();
        log.SetLevel(bfrost::Channel::Game, bfrost::LogLevel::Warn);
        bfrost::Config settings;
        settings.LoadText("[logLevels]\ngame = loud\n");

        bfrost::ApplyLogSettings(settings);

        CHECK(log.IsEnabled(bfrost::Channel::Game, bfrost::LogLevel::Warn));
        CHECK_FALSE(log.IsEnabled(bfrost::Channel::Game, bfrost::LogLevel::Info));
    }

    TEST_CASE("LoadEngineSettingsWithoutAFileReportsIt")
    {
        bfrost::Config settings;

        const bool isLoaded = bfrost::LoadEngineSettings(settings, "configTest/nowhere");

        CHECK_FALSE(isLoaded);
    }

    TEST_CASE("LoadEngineSettingsBrokenUserFileKeepsTheEngineSettings")
    {
        Write("configTest/brokenUser/engine.ini", "[window]\nwidth = 800\n");
        Write("configTest/brokenUser/user.ini", "not a setting\n");
        bfrost::Config settings;

        const bool isLoaded = bfrost::LoadEngineSettings(settings, "configTest/brokenUser");

        CHECK(isLoaded);
        CHECK(settings.Find("window", "width") == "800");
    }

    TEST_CASE("ApplyLogSettingsAbsoluteFilePathIsRefusedWithAWarning")
    {
        std::filesystem::remove_all("configTest/absolute");
        REQUIRE(bfrost::Log::Instance().OpenFile("configTest/absolute/warnings.log"));
        bfrost::Log::Instance().SetLevel(bfrost::Channel::Base, bfrost::LogLevel::Warn);
        const std::filesystem::path outside = std::filesystem::absolute("configTest/absolute/refused.log");
        bfrost::Config settings;
        settings.LoadText("[log]\nfile = " + outside.string() + "\n");

        bfrost::ApplyLogSettings(settings);

        CHECK_FALSE(std::filesystem::exists(outside));
        CHECK(Read("configTest/absolute/warnings.log").find("log file refused") != std::string::npos);
    }

    TEST_CASE("ApplyLogSettingsParentFolderInFilePathIsRefusedWithAWarning")
    {
        std::filesystem::remove_all("configTest/parent");
        REQUIRE(bfrost::Log::Instance().OpenFile("configTest/parent/warnings.log"));
        bfrost::Log::Instance().SetLevel(bfrost::Channel::Base, bfrost::LogLevel::Warn);
        bfrost::Config settings;
        settings.LoadText("[log]\nfile = configTest/parent/inner/../refused.log\n");

        bfrost::ApplyLogSettings(settings);

        CHECK_FALSE(std::filesystem::exists("configTest/parent/refused.log"));
        CHECK(Read("configTest/parent/warnings.log").find("log file refused") != std::string::npos);
    }

    TEST_CASE("LoadEngineSettingsBrokenFileWarnsThatItIsMissingOrHasABadLine")
    {
        std::filesystem::remove_all("configTest/warned");
        REQUIRE(bfrost::Log::Instance().OpenFile("configTest/warned/warnings.log"));
        bfrost::Log::Instance().SetLevel(bfrost::Channel::Base, bfrost::LogLevel::Warn);
        Write("configTest/warned/engine.ini", "not a setting\n");
        bfrost::Config settings;

        const bool isLoaded = bfrost::LoadEngineSettings(settings, "configTest/warned");

        CHECK_FALSE(isLoaded);
        CHECK(Read("configTest/warned/warnings.log").find("missing or have a bad line") != std::string::npos);
    }

    TEST_CASE("LoadEngineSettingsMovedKeyInUserFileIsLogged")
    {
        std::filesystem::remove_all("configTest/LoadEngineSettingsMovedKeyInUserFileIsLogged");
        REQUIRE(
            bfrost::Log::Instance().OpenFile("configTest/LoadEngineSettingsMovedKeyInUserFileIsLogged/warnings.log"));
        bfrost::Log::Instance().SetLevel(bfrost::Channel::Base, bfrost::LogLevel::Warn);
        Write("configTest/LoadEngineSettingsMovedKeyInUserFileIsLogged/engine.ini", "[logLevels]\ngame = info\n");
        Write("configTest/LoadEngineSettingsMovedKeyInUserFileIsLogged/user.ini", "[log]\ngame = trace\n");
        bfrost::Config settings;

        bfrost::LoadEngineSettings(settings, "configTest/LoadEngineSettingsMovedKeyInUserFileIsLogged");

        const std::string warnings = Read("configTest/LoadEngineSettingsMovedKeyInUserFileIsLogged/warnings.log");
        CHECK(warnings.find("unknown user setting key=log.game") != std::string::npos);
    }

    TEST_CASE("LoadEngineSettingsUnknownKeyInUserFileIsLogged")
    {
        std::filesystem::remove_all("configTest/LoadEngineSettingsUnknownKeyInUserFileIsLogged");
        REQUIRE(
            bfrost::Log::Instance().OpenFile("configTest/LoadEngineSettingsUnknownKeyInUserFileIsLogged/warnings.log"));
        bfrost::Log::Instance().SetLevel(bfrost::Channel::Base, bfrost::LogLevel::Warn);
        Write("configTest/LoadEngineSettingsUnknownKeyInUserFileIsLogged/engine.ini", "[window]\nwidth = 800\n");
        Write("configTest/LoadEngineSettingsUnknownKeyInUserFileIsLogged/user.ini",
              "[window]\nWidth = 640\ndepth = 2\n");
        bfrost::Config settings;

        bfrost::LoadEngineSettings(settings, "configTest/LoadEngineSettingsUnknownKeyInUserFileIsLogged");

        const std::string warnings = Read("configTest/LoadEngineSettingsUnknownKeyInUserFileIsLogged/warnings.log");
        CHECK(warnings.find("unknown user setting key=window.depth") != std::string::npos);
        CHECK(warnings.find("window.width") == std::string::npos);
    }
}  // namespace
