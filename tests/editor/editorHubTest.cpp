#include "../application/fakeRenderer.h"
#include "hub/hubWindow.h"
#include "hub/projects.h"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace
{
    using bfrost::editor::NewCommand;
    using bfrost::editor::NewProject;
    using bfrost::editor::OpenCommand;
    using bfrost::editor::WhyNotTrash;

    struct Root
    {
    public:
        explicit Root(const char* name) : Path(std::filesystem::temp_directory_path() / name)
        {
            std::filesystem::remove_all(Path);
            std::filesystem::create_directories(Path / "games");
        }

        void Make(const char* folder) const
        {
            std::filesystem::create_directories(Path / "games" / folder / "src");
            std::ofstream(Path / "games" / folder / "game.json") << "{}\n";
        }

        std::filesystem::path Path;
    };

    TEST_CASE("NewProjectAsksTheToolForAFolderInGames")
    {
        const Root root{"bfrostHubNew"};

        const NewCommand made = NewProject(root.Path, "SkyRace");

        CHECK(made.Problem.empty());
        CHECK((made.Words == std::vector<std::string>{(root.Path / "build/sdk/bin/bfrostTool").string(), "new",
                                                      (root.Path / "games/skyRace").string()}));
    }

    TEST_CASE("OpenCommandGivesTheFolderSoANameIsNeverReadAsAnOption")
    {
        const Root root{"bfrostHubOpen"};
        root.Make("--help");

        const std::vector<std::string> words = OpenCommand(root.Path, root.Path / "games/--help");

        CHECK((words == std::vector<std::string>{(root.Path / "bfrost").string(), "edit",
                                                 (root.Path / "games/--help").string()}));
    }

    TEST_CASE("NewProjectRefusesBadNamesAndFoldersThatExist")
    {
        const Root root{"bfrostHubRefuse"};
        std::filesystem::create_directories(root.Path / "games/taken");

        const NewCommand empty = NewProject(root.Path, "");
        const NewCommand outside = NewProject(root.Path, "../x");
        const NewCommand digit = NewProject(root.Path, "1st");
        const NewCommand taken = NewProject(root.Path, "Taken");

        CHECK(empty.Words.empty());
        CHECK(outside.Words.empty());
        CHECK(digit.Words.empty());
        CHECK(taken.Words.empty());
        CHECK_FALSE(taken.Problem.empty());
    }

    TEST_CASE("OnlyANamedProjectInsideGamesMayGoToTheTrash")
    {
        const Root root{"bfrostHubTrash"};
        root.Make("jet");
        std::filesystem::create_directories(root.Path / "games/plain");
        std::filesystem::create_directory_symlink(root.Path / "games/jet", root.Path / "games/link");
        const std::filesystem::path jet = root.Path / "games/jet";

        CHECK(WhyNotTrash(root.Path, jet, "jet").empty());
        CHECK_FALSE(WhyNotTrash(root.Path, jet, "Jet").empty());
        CHECK_FALSE(WhyNotTrash(root.Path, jet, "").empty());
        CHECK_FALSE(WhyNotTrash(root.Path, root.Path / "games/plain", "plain").empty());
        CHECK_FALSE(WhyNotTrash(root.Path, root.Path / "games/link", "link").empty());
        CHECK_FALSE(WhyNotTrash(root.Path, root.Path / "games", "games").empty());
        CHECK_FALSE(WhyNotTrash(root.Path, jet / "src", "src").empty());
        CHECK_FALSE(WhyNotTrash(root.Path, root.Path / "games/jet/../..", "bfrostHubTrash").empty());
        CHECK(std::filesystem::exists(jet / "game.json"));
    }

    TEST_CASE("HubDrawsItsProjects")
    {
        const Root root{"bfrostHubDraw"};
        root.Make("jet");
        const auto hub = bfrost::editor::MakeHub({}, root.Path);
        FakeScreen screen;
        FakeRenderer renderer{screen};
        bfrost::world::World world;

        const bool isTaken = hub->Draw(world, {.FrameSeconds = 0.016F, .Screen = {1280.0F, 720.0F}}, 1, {}, renderer);

        CHECK(isTaken);
    }

}  // namespace
