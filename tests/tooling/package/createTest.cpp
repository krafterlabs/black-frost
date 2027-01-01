#include "tooling/package/create.h"

#include "tooling/assets/readFile.h"
#include "tooling/package/command.h"

#include <base/version.h>

#include <doctest/doctest.h>

#include <filesystem>
#include <format>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    using bfrost::tooling::Create;

    struct Engine
    {
    public:
        explicit Engine(const char* name) : Path(std::filesystem::temp_directory_path() / name)
        {
            std::filesystem::remove_all(Path);
            std::filesystem::create_directories(Path / "game");
            std::filesystem::copy(std::filesystem::path(BFROST_SOURCE) / "samples/newGame", Path / "game/template",
                                  std::filesystem::copy_options::recursive);
        }

        std::filesystem::path Path;
    };

    std::string Text(const std::filesystem::path& path)
    {
        return bfrost::tooling::ReadFile(path).value_or("");
    }

    TEST_CASE("CreateWritesACompleteProjectNamedAfterItsFolder")
    {
        const Engine engine{"bfrostToolNew"};
        const std::filesystem::path game = engine.Path / "skyRace";
        std::filesystem::create_directories(game);

        const bool isMade = Create(engine.Path, game);

        REQUIRE(isMade);
        CHECK(Text(game / "game.json") ==
              std::format("{{\n    \"name\": \"SkyRace\",\n    \"engine\": \"{}\"\n}}\n", bfrost::VERSION));
        CHECK(Text(game / "src/mainModule.cpp").find("Run(\"SkyRace\"") != std::string::npos);
        CHECK(Text(game / "README.md").find("dist/SkyRace.app") != std::string::npos);
        CHECK(Text(game / "CLAUDE.md") == "@AGENTS.md\n");
        for (const char* file :
             {"AGENTS.md", ".gitignore", "config/engine.ini", "assetsSrc/.gitkeep", "tests/newGameTest.cpp"})
        {
            CHECK(std::filesystem::exists(game / file));
        }
    }

    TEST_CASE("CreateNeverWritesIntoAFolderInUseALinkOrABadName")
    {
        const Engine engine{"bfrostToolNewRefused"};
        std::filesystem::create_directories(engine.Path / "taken");
        std::ofstream(engine.Path / "taken/notes.txt") << "mine";
        std::filesystem::create_directories(engine.Path / "empty");
        std::filesystem::create_directory_symlink(engine.Path / "empty", engine.Path / "linked");

        const bool isTaken = Create(engine.Path, engine.Path / "taken");
        const bool isLinked = Create(engine.Path, engine.Path / "linked");
        const bool isBadName = Create(engine.Path, engine.Path / "1st");
        const bool isNoTemplate = Create(engine.Path / "nowhere", engine.Path / "fine");

        CHECK_FALSE(isTaken);
        CHECK_FALSE(isLinked);
        CHECK_FALSE(isBadName);
        CHECK_FALSE(isNoTemplate);
        CHECK_FALSE(std::filesystem::exists(engine.Path / "taken/game.json"));
        CHECK_FALSE(std::filesystem::exists(engine.Path / "empty/game.json"));
        CHECK_FALSE(std::filesystem::exists(engine.Path / "fine"));
    }

    TEST_CASE("EveryToolCommandInTheNewProjectsGuidesExists")
    {
        std::vector<std::string> commands;
        for (const char* file : {"README.md", "AGENTS.md"})
        {
            std::istringstream lines(Text(std::filesystem::path(BFROST_SOURCE) / "samples/newGame" / file));
            bool isCode = false;
            for (std::string line; std::getline(lines, line);)
            {
                if (line.starts_with("```"))
                {
                    isCode = !isCode;
                }
                else if (isCode)
                {
                    commands.push_back(line);
                }
            }
        }

        REQUIRE_FALSE(commands.empty());
        for (const std::string& command : commands)
        {
            std::istringstream words(command);
            std::string program;
            words >> program;
            std::vector<std::string> arguments;
            for (std::string word; words >> word;)
            {
                arguments.push_back(word);
            }

            const std::vector<std::string_view> views(arguments.begin(), arguments.end());
            CHECK(program == "bfrostTool");
            CHECK(bfrost::tooling::ParseCommand(views).has_value());
        }
    }
}  // namespace
