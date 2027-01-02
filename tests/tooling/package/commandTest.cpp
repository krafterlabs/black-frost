#include "tooling/package/command.h"

#include <doctest/doctest.h>

#include <initializer_list>
#include <vector>

namespace
{
    using bfrost::tooling::Action;
    using bfrost::tooling::Command;

    std::optional<Command> Parse(std::initializer_list<std::string_view> words)
    {
        const std::vector<std::string_view> arguments(words);
        return bfrost::tooling::ParseCommand(arguments);
    }

    TEST_CASE("CommandTestUsesDebugByDefault")
    {
        const std::initializer_list<std::string_view> words{"test", "myGame"};

        const Command command = Parse(words).value_or(Command{});

        CHECK(command.Wanted == Action::Test);
        CHECK(command.Game == "myGame");
        CHECK(command.Kind == "debug");
    }

    TEST_CASE("CommandVersionStandsAlone")
    {
        const std::initializer_list<std::string_view> words{"--version"};

        const Command command = Parse(words).value_or(Command{});

        CHECK(command.Wanted == Action::Version);
    }

    TEST_CASE("CommandNewTakesAFolder")
    {
        const std::initializer_list<std::string_view> words{"new", "myGame"};

        const Command command = Parse(words).value_or(Command{});

        CHECK(command.Wanted == Action::New);
        CHECK(command.Game == "myGame");
    }

    TEST_CASE("CommandTestTakesAConfig")
    {
        const std::initializer_list<std::string_view> words{"test", "myGame", "--config", "dist"};

        const Command command = Parse(words).value_or(Command{});

        CHECK(command.Kind == "dist");
    }

    TEST_CASE("CommandBuildUsesReleaseByDefault")
    {
        const std::initializer_list<std::string_view> words{"build", "myGame"};

        const Command command = Parse(words).value_or(Command{});

        CHECK(command.Wanted == Action::Build);
        CHECK(command.Kind == "release");
    }

    TEST_CASE("CommandPackageAlwaysBuildsDist")
    {
        const std::initializer_list<std::string_view> words{"package", "myGame", "--platform", "mac"};

        const Command command = Parse(words).value_or(Command{});

        CHECK(command.Wanted == Action::Package);
        CHECK(command.Kind == "dist");
    }

    TEST_CASE("CommandBrokenArgumentsAreRefused")
    {
        const std::initializer_list<std::initializer_list<std::string_view>> broken{
            {},
            {"test"},
            {"build"},
            {"new", "myGame", "--config", "dist"},
            {"test", "myGame", "--config"},
            {"test", "myGame", "--config", "fast"},
            {"test", "myGame", "--platform", "mac"},
            {"package", "myGame", "--platform", "web"},
            {"package", "myGame", "--config", "debug"}};

        for (const auto& words : broken)
        {
            const std::optional<Command> command = Parse(words);

            CHECK_FALSE(command.has_value());
        }
    }
}  // namespace
