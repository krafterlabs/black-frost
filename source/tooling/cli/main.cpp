#include "tooling/package/command.h"
#include "tooling/package/create.h"
#include "tooling/package/package.h"
#include "tooling/package/project.h"

#include <base/diagnostics/logMacros.h>
#include <base/version.h>
#include <platform/programFolder.h>

#include <system_error>
#include <vector>

int main(int count, char** values)
{
    const std::vector<std::string_view> arguments(values + 1, values + count);
    const std::optional<bfrost::tooling::Command> command = bfrost::tooling::ParseCommand(arguments);
    if (!command)
    {
        BFROST_LOG_ERROR(Base, "use: bfrostTool --version");
        BFROST_LOG_ERROR(Base, "use: bfrostTool new <folder>");
        BFROST_LOG_ERROR(Base, "use: bfrostTool test <game> [--config debug|release|dist]");
        BFROST_LOG_ERROR(Base, "use: bfrostTool build <game> [--config debug|release|dist]");
        BFROST_LOG_ERROR(Base, "use: bfrostTool package <game> [--platform mac]; web is not built");
        return 2;
    }

    if (command->Wanted == bfrost::tooling::Action::Version)
    {
        BFROST_LOG_INFO(Base, "blackfrost version={} commit={} build={} platform={}", bfrost::VERSION, bfrost::COMMIT,
                        bfrost::BUILD_KIND, bfrost::PLATFORM);
        return 0;
    }

    const std::filesystem::path sdk = bfrost::platform::ProgramFolder().parent_path();
    if (command->Wanted == bfrost::tooling::Action::New)
    {
        return bfrost::tooling::Create(sdk, command->Game) ? 0 : 1;
    }

    std::error_code missing;
    const std::filesystem::path game = std::filesystem::canonical(command->Game, missing);
    if (missing || !std::filesystem::is_directory(game, missing) || game.string().find(';') != std::string::npos)
    {
        BFROST_LOG_ERROR(Base, "game folder refused path={}", command->Game.string());
        return 2;
    }

    const bool isDone = command->Wanted == bfrost::tooling::Action::Package ? bfrost::tooling::Package(sdk, game)
                        : command->Wanted == bfrost::tooling::Action::Build
                            ? bfrost::tooling::Compile(sdk, game, command->Kind)
                            : bfrost::tooling::Test(sdk, game, command->Kind);
    return isDone ? 0 : 1;
}
