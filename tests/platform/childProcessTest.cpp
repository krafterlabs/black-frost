#include <platform/childProcess.h>

#include <doctest/doctest.h>

#include <chrono>
#include <string>
#include <thread>
#include <vector>

namespace
{
    using bfrost::platform::ChildProcess;

#if defined(__EMSCRIPTEN__)
    TEST_CASE("ChildProcessCannotStartInABrowser")
    {
        ChildProcess process;
        const std::vector<std::string> command{"printf", "out"};

        const bool isStarted = process.Start(command);

        CHECK_FALSE(isStarted);
        CHECK_FALSE(process.IsRunning());
    }
#else
    bfrost::i32 Finish(ChildProcess& process, std::string& output)
    {
        for (int poll = 0; poll < 500; ++poll)
        {
            if (const auto code = process.Poll(output))
            {
                return *code;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        return -1;
    }

    TEST_CASE("ChildProcessGivesItsOutputAndExitCode")
    {
        ChildProcess process;
        const std::vector<std::string> command{"/bin/sh", "-c", "echo out; echo err >&2; exit 3"};
        std::string output;

        const bool isStarted = process.Start(command);
        const bfrost::i32 code = Finish(process, output);

        CHECK(isStarted);
        CHECK(code == 3);
        CHECK(output == "out\nerr\n");
        CHECK_FALSE(process.IsRunning());
    }

    TEST_CASE("ChildProcessPassesArgumentsWithoutAShell")
    {
        ChildProcess process;
        const std::vector<std::string> command{"printf", "%s", "a b; echo $HOME"};
        std::string output;

        process.Start(command);
        Finish(process, output);

        CHECK(output == "a b; echo $HOME");
    }

    TEST_CASE("ChildProcessReportsAMissingProgramAndStopsARunningOne")
    {
        ChildProcess missing;
        ChildProcess sleeper;
        const std::vector<std::string> nothing{"bfrost-no-such-program"};
        const std::vector<std::string> sleep{"sleep", "30"};

        const bool isMissingStarted = missing.Start(nothing);
        sleeper.Start(sleep);
        const bool wasRunning = sleeper.IsRunning();
        sleeper.Stop();

        CHECK_FALSE(isMissingStarted);
        CHECK(wasRunning);
        CHECK_FALSE(sleeper.IsRunning());
    }
#endif

}  // namespace
