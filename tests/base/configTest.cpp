#include <base/config/engineSettings.h>
#include <base/diagnostics/logMacros.h>

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace {

    void Write(const std::string& path, const char* text) {
        std::filesystem::create_directories(std::filesystem::path(path).parent_path());
        std::ofstream(path, std::ios::trunc) << text;
    }

    TEST_CASE("LoadEngineSettingsUserFileOverridesEngineFile") {
        // Arrange
        Write("configTest/override/engine.ini", "[log]\nbase = warn\ngame = info\nfile =\n");
        Write("configTest/override/user.ini", "[log]\ngame = trace\n");
        bfrost::Config settings;

        // Act
        const bool isLoaded = bfrost::LoadEngineSettings(settings, "configTest/override");

        // Assert
        CHECK_MESSAGE((isLoaded), "engine settings load");
        CHECK_MESSAGE((settings.Find("log", "base") == "warn"), "value from engine.ini");
        CHECK_MESSAGE((settings.Find("log", "game") == "trace"), "user.ini overrides engine.ini");
    }

    TEST_CASE("ApplyLogSettingsLevelInFileSetsChannelLevel") {
        // Arrange
        bfrost::Config settings;
        CHECK_MESSAGE((settings.Set("log", "base", "warn")), "set base level");
        CHECK_MESSAGE((settings.Set("log", "game", "trace")), "set game level");

        // Act
        bfrost::ApplyLogSettings(settings);

        // Assert
        const bfrost::Log& log = bfrost::Log::Instance();
        CHECK_MESSAGE((log.IsEnabled(bfrost::Channel::Game, bfrost::LogLevel::Trace)), "level applied to game");
        CHECK_MESSAGE((!log.IsEnabled(bfrost::Channel::Base, bfrost::LogLevel::Info)), "level applied to base");
    }

    TEST_CASE("FindAbsentKeyReturnsNothing") {
        // Arrange
        const bfrost::Config settings;

        // Act
        const auto value = settings.Find("log", "missing");

        // Assert
        CHECK_MESSAGE((!value), "absent key");
    }

    TEST_CASE("SetInvalidEntryIsRefused") {
        // Arrange
        bfrost::Config settings;

        // Act
        const bool isNewLineAccepted = settings.Set("log", "game", "two\nlines");
        const bool isBadKeyAccepted = settings.Set("log", "a=b", "1");

        // Assert
        CHECK_MESSAGE((!isNewLineAccepted), "new line refused");
        CHECK_MESSAGE((!isBadKeyAccepted), "bad key refused");
    }

    TEST_CASE("SaveTwoSectionsLoadsTheSameValues") {
        // Arrange
        std::filesystem::create_directories("configTest");
        bfrost::Config settings;
        CHECK_MESSAGE((settings.Set("log", "game", "error")), "set first section");
        CHECK_MESSAGE((settings.Set("window", "width", "1280")), "set second section");

        // Act
        const bool isSaved = settings.Save("configTest/saved.ini");
        bfrost::Config reloaded;
        const bool isLoaded = reloaded.Load("configTest/saved.ini");

        // Assert
        CHECK_MESSAGE((isSaved && isLoaded), "save and load");
        CHECK_MESSAGE((reloaded.Find("log", "game") == "error"), "saved value");
        CHECK_MESSAGE((reloaded.Find("window", "width") == "1280"), "saved second section");
    }

    TEST_CASE("LoadAbsentFileFails") {
        // Arrange
        bfrost::Config settings;

        // Act
        const bool isLoaded = settings.Load("configTest/absent.ini");

        // Assert
        CHECK_MESSAGE((!isLoaded), "absent file");
    }

    TEST_CASE("LoadMalformedLineFails") {
        // Arrange
        Write("configTest/bad.ini", "[log]\nnot a setting\n");
        bfrost::Config settings;

        // Act
        const bool isLoaded = settings.Load("configTest/bad.ini");

        // Assert
        CHECK_MESSAGE((!isLoaded), "malformed line");
    }

    TEST_CASE("SaveVeryLongValueLoadsItWhole") {
        // Arrange
        std::filesystem::create_directories("configTest");
        const std::string longValue(5000, 'x');
        bfrost::Config settings;
        REQUIRE(settings.Set("log", "long", longValue));

        // Act
        const bool isSaved = settings.Save("configTest/long.ini");
        bfrost::Config reloaded;
        const bool isLoaded = reloaded.Load("configTest/long.ini");

        // Assert
        CHECK_MESSAGE((isSaved && isLoaded), "save and load");
        CHECK_MESSAGE((reloaded.Find("log", "long") == longValue), "whole value");
    }

    TEST_CASE("ReadPresentValuesGivesThem") {
        // Arrange
        bfrost::Config settings;
        REQUIRE(settings.Set("a", "count", "7"));
        REQUIRE(settings.Set("a", "amount", "0.5"));
        REQUIRE(settings.Set("a", "on", "true"));

        // Act
        const bfrost::u32 count = settings.ReadU32("a", "count", 1);
        const bfrost::f32 amount = settings.ReadF32("a", "amount", 1.0F);
        const bool isOn = settings.ReadBool("a", "on", false);

        // Assert
        CHECK(count == 7);
        CHECK(amount == 0.5F);
        CHECK(isOn);
    }

    TEST_CASE("ReadBrokenValuesGivesTheFallbacks") {
        // Arrange
        bfrost::Config settings;
        REQUIRE(settings.Set("a", "count", "-7"));
        REQUIRE(settings.Set("a", "amount", "half"));
        REQUIRE(settings.Set("a", "on", "yes"));

        // Act
        const bfrost::u32 count = settings.ReadU32("a", "count", 1);
        const bfrost::f32 amount = settings.ReadF32("a", "amount", 1.0F);
        const bool isOn = settings.ReadBool("a", "on", false);

        // Assert
        CHECK(count == 1);
        CHECK(amount == 1.0F);
        CHECK_FALSE(isOn);
    }

    TEST_CASE("ApplyLogSettingsFileSizeAndCountRotateTheFile") {
        // Arrange
        std::filesystem::remove_all("configTest/rotate");
        bfrost::Config settings;
        REQUIRE(settings.Set("log", "file", "configTest/rotate/game.log"));
        REQUIRE(settings.Set("log", "fileMegabytes", "1"));
        REQUIRE(settings.Set("log", "fileCount", "1"));
        const std::string message(600'000, 'x');

        // Act
        bfrost::ApplyLogSettings(settings);
        BFROST_LOG_WARN(Game, "{}", message);
        BFROST_LOG_WARN(Game, "{}", message);

        // Assert
        CHECK(std::filesystem::exists("configTest/rotate/game.1.log"));
    }

}  // namespace
