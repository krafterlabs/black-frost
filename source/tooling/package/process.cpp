#include "tooling/package/process.h"

#include <base/diagnostics/logMacros.h>

#include <spawn.h>
#include <sys/wait.h>

#include <vector>

extern "C" char** environ;

namespace bfrost::tooling
{

    bool RunProgram(std::span<const std::string> arguments)
    {
        std::vector<std::string> copies(arguments.begin(), arguments.end());
        std::vector<char*> pointers;
        pointers.reserve(copies.size() + 1);
        for (std::string& argument : copies)
        {
            pointers.push_back(argument.data());
        }

        pointers.push_back(nullptr);
        pid_t child = 0;
        if (posix_spawnp(&child, pointers.front(), nullptr, nullptr, pointers.data(), environ) != 0)
        {
            BFROST_LOG_ERROR(Base, "program not started name={}", copies.front());
            return false;
        }

        int status = 0;
        return waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }

}  // namespace bfrost::tooling
