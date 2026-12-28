#include "raylibLog.h"

#include <base/diagnostics/log.h>

#include <doctest/doctest.h>
#include <raylib.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace {
    TEST_CASE("RaylibLogWarningReachesTheEngineLogAndChatterStaysHidden") {
        // Arrange
        const char* path = "logs/raylib.log";
        std::filesystem::remove(path);
        REQUIRE(bfrost::Log::Instance().OpenFile(path));
        bfrost::platform::UseEngineLog();

        // Act
        TraceLog(LOG_WARNING, "asset %d missing", 7);
        TraceLog(LOG_INFO, "startup chatter");

        // Assert
        std::ifstream file(path);
        const std::string written{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        CHECK(written.find("[bfrost::engine]") != std::string::npos);
        CHECK(written.find("WARN: asset 7 missing") != std::string::npos);
        CHECK(written.find("chatter") == std::string::npos);
    }

    TEST_CASE("RaylibLogLongWarningIsKeptWhole") {
        // Arrange
        const char* path = "logs/raylibLong.log";
        std::filesystem::remove(path);
        REQUIRE(bfrost::Log::Instance().OpenFile(path));
        bfrost::platform::UseEngineLog();
        const std::string message(5000, 'x');

        // Act
        TraceLog(LOG_WARNING, "%s", message.c_str());

        // Assert
        std::ifstream file(path);
        const std::string written{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        CHECK(written.find(message) != std::string::npos);
    }
}  // namespace
