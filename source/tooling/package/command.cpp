#include "tooling/package/command.h"

namespace bfrost::tooling
{

    std::optional<Command> ParseCommand(std::span<const std::string_view> arguments)
    {
        if (arguments.size() == 1 && arguments[0] == "--version")
        {
            Command version;
            version.Wanted = Action::Version;
            return version;
        }

        if (arguments.size() != 2 && arguments.size() != 4)
        {
            return std::nullopt;
        }

        Command command;
        if (arguments.size() == 2 && arguments[0] == "new")
        {
            command.Wanted = Action::New;
            command.Game = arguments[1];
            return command;
        }

        const bool isPackage = arguments[0] == "package";
        const bool isBuild = arguments[0] == "build";
        if (!isPackage && !isBuild && arguments[0] != "test")
        {
            return std::nullopt;
        }

        command.Wanted = isPackage ? Action::Package : isBuild ? Action::Build : Action::Test;
        command.Game = arguments[1];
        command.Kind = isPackage ? "dist" : isBuild ? "release" : "debug";
        if (arguments.size() == 2)
        {
            return command;
        }

        const std::string_view value = arguments[3];
        if (isPackage)
        {
            return arguments[2] == "--platform" && value == "mac" ? std::optional(command) : std::nullopt;
        }

        if (arguments[2] != "--config" || (value != "debug" && value != "release" && value != "dist"))
        {
            return std::nullopt;
        }

        command.Kind = value;
        return command;
    }

}  // namespace bfrost::tooling
