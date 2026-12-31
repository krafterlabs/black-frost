#include <base/diagnostics/logMacros.h>

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace
{

    bfrost::Log& OpenEmptyLog(const char* path)
    {
        std::filesystem::remove(path);
        bfrost::Log& log = bfrost::Log::Instance();
        // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks): inside doctest
        CHECK_MESSAGE((log.OpenFile(path)), "open log file");
        log.SetLevel(bfrost::Channel::Base, bfrost::LogLevel::Warn);
        return log;
    }

    std::string Read(const char* path)
    {
        std::ifstream file(path);
        return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }

    TEST_CASE("LogBelowChannelLevelDoesNotEvaluateArguments")
    {
        OpenEmptyLog("logs/below.log");
        int evaluations = 0;

        BFROST_LOG_INFO(Base, "hidden {}", ++evaluations);

        CHECK_MESSAGE((evaluations == 0), "argument not evaluated");
        CHECK_MESSAGE((Read("logs/below.log").find("INFO") == std::string::npos), "nothing written");
    }

    TEST_CASE("LogFileOpenedTwiceWritesEachLineOnce")
    {
        bfrost::Log& log = OpenEmptyLog("logs/once.log");
        CHECK_MESSAGE((log.OpenFile("logs/once.log")), "open the same file again");

        BFROST_LOG_WARN(Base, "shown once");

        const std::string written = Read("logs/once.log");
        CHECK_MESSAGE((written.find("[bfrost::base] ") != std::string::npos), "channel written");
        CHECK_MESSAGE((written.find("WARN: shown once") != std::string::npos), "level and message written");
        CHECK_MESSAGE((written.find("shown once") == written.rfind("shown once")), "written once");
    }

    TEST_CASE("LogLongMessageIsWrittenWhole")
    {
        OpenEmptyLog("logs/long.log");
        const std::string message(5000, 'x');

        BFROST_LOG_WARN(Base, "{}", message);

        const std::string written = Read("logs/long.log");
        CHECK_MESSAGE((written.find(message) != std::string::npos), "whole message");
    }

    TEST_CASE("LogErrorOnCriticalChannelIsStillWritten")
    {
        bfrost::Log& log = OpenEmptyLog("logs/error.log");
        log.SetLevel(bfrost::Channel::Base, bfrost::LogLevel::Critical);

        BFROST_LOG_ERROR(Base, "still shown");

        // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks): inside doctest
        CHECK_MESSAGE((Read("logs/error.log").find("ERROR: still shown") != std::string::npos), "error written");
    }

    TEST_CASE("LogKeptLinesHoldTheNewestOnesUpToTheLimit")
    {
        bfrost::Log& log = OpenEmptyLog("logs/kept.log");
        log.KeepLines(2);
        const bfrost::u64 before = log.Written();

        BFROST_LOG_WARN(Base, "first");
        BFROST_LOG_WARN(Base, "second");
        BFROST_LOG_WARN(Base, "third");

        const std::vector<std::string> lines = log.Lines();
        const bool hasTwoLines = lines.size() == 2;
        REQUIRE(hasTwoLines);
        const bool isOldestKept = lines[0].ends_with("WARN: second");
        const bool isNewestKept = lines[1].ends_with("WARN: third");
        CHECK(isOldestKept);
        CHECK(isNewestKept);
        const bool countedAll = log.Written() == before + 3;
        CHECK(countedAll);
    }
}  // namespace
