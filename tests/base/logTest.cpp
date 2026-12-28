#include <base/diagnostics/logMacros.h>

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace {

    bfrost::Log& OpenEmptyLog(const char* path) {
        std::filesystem::remove(path);
        bfrost::Log& log = bfrost::Log::Instance();
        CHECK_MESSAGE((log.OpenFile(path)), "open log file");
        log.SetLevel(bfrost::Channel::Base, bfrost::LogLevel::Warn);
        return log;
    }

    std::string Read(const char* path) {
        std::ifstream file(path);
        return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }

    TEST_CASE("LogBelowChannelLevelDoesNotEvaluateArguments") {
        // Arrange
        OpenEmptyLog("logs/below.log");
        int evaluations = 0;

        // Act
        BFROST_LOG_INFO(Base, "hidden {}", ++evaluations);

        // Assert
        CHECK_MESSAGE((evaluations == 0), "argument not evaluated");
        CHECK_MESSAGE((Read("logs/below.log").find("INFO") == std::string::npos), "nothing written");
    }

    TEST_CASE("LogFileOpenedTwiceWritesEachLineOnce") {
        // Arrange
        bfrost::Log& log = OpenEmptyLog("logs/once.log");
        CHECK_MESSAGE((log.OpenFile("logs/once.log")), "open the same file again");

        // Act
        BFROST_LOG_WARN(Base, "shown once");

        // Assert
        const std::string written = Read("logs/once.log");
        CHECK_MESSAGE((written.find("[bfrost::base] ") != std::string::npos), "channel written");
        CHECK_MESSAGE((written.find("WARN: shown once") != std::string::npos), "level and message written");
        CHECK_MESSAGE((written.find("shown once") == written.rfind("shown once")), "written once");
    }

    TEST_CASE("LogLongMessageIsWrittenWhole") {
        // Arrange
        OpenEmptyLog("logs/long.log");
        const std::string message(5000, 'x');

        // Act
        BFROST_LOG_WARN(Base, "{}", message);

        // Assert
        const std::string written = Read("logs/long.log");
        CHECK_MESSAGE((written.find(message) != std::string::npos), "whole message");
    }

    TEST_CASE("LogErrorOnCriticalChannelIsStillWritten") {
        // Arrange
        bfrost::Log& log = OpenEmptyLog("logs/error.log");
        log.SetLevel(bfrost::Channel::Base, bfrost::LogLevel::Critical);

        // Act
        BFROST_LOG_ERROR(Base, "still shown");

        // Assert
        CHECK_MESSAGE((Read("logs/error.log").find("ERROR: still shown") != std::string::npos), "error written");
    }

}  // namespace
