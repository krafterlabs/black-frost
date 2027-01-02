#include "tooling/package/project.h"

#include "tooling/package/process.h"

#include <unistd.h>

#include <algorithm>
#include <string>
#include <vector>

namespace bfrost::tooling
{

    bool Compile(const std::filesystem::path& sdk, const std::filesystem::path& game, std::string_view kind)
    {
        const std::filesystem::path build = game / "build" / kind;
        const std::vector<std::string> configure{"cmake",
                                                 "-G",
                                                 "Ninja",
                                                 "-S",
                                                 (sdk / "game").string(),
                                                 "-B",
                                                 build.string(),
                                                 "-DBFROST_GAME=" + game.string(),
                                                 "-Dbfrost_DIR=" + (sdk / kind / "lib" / "cmake" / "bfrost").string(),
                                                 std::string("-DCMAKE_BUILD_TYPE=") +
                                                     (kind == "debug" ? "Debug" : "Release"),
                                                 "-DCMAKE_MESSAGE_LOG_LEVEL=ERROR"};

        const std::vector<std::string> compile{"cmake", "--build", build.string()};
        return RunProgram(configure) && RunProgram(compile);
    }

    bool Test(const std::filesystem::path& sdk, const std::filesystem::path& game, std::string_view kind)
    {
        const long processors = std::max(1L, sysconf(_SC_NPROCESSORS_ONLN));
        const std::vector<std::string> test{"ctest",
                                            "--test-dir",
                                            (game / "build" / kind).string(),
                                            "--output-on-failure",
                                            "--no-tests=error",
                                            "--parallel",
                                            std::to_string(processors)};

        return Compile(sdk, game, kind) && RunProgram(test);
    }

}  // namespace bfrost::tooling
