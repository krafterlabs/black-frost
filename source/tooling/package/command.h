#pragma once

#include <base/types.h>

#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace bfrost::tooling
{

    enum class Action : u8
    {
        New,
        Version,
        Test,
        Build,
        Package
    };

    struct Command
    {
    public:
        Action Wanted = Action::Test;
        std::filesystem::path Game;
        std::string Kind = "debug";
    };

    std::optional<Command> ParseCommand(std::span<const std::string_view> arguments);

}  // namespace bfrost::tooling
