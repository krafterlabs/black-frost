#include "../application/fakeRenderer.h"
#include "hub/hubWindow.h"
#include "hub/projects.h"

#include <base/version.h>

#include <doctest/doctest.h>

#include <filesystem>
#include <format>
#include <fstream>
#include <sstream>
#include <string>

namespace
{
    using bfrost::editor::ListProjects;
    using bfrost::editor::NewProject;
    using bfrost::editor::WhyNotTrash;

    struct Root
    {
    public:
        explicit Root(const char* name) : Path(std::filesystem::temp_directory_path() / name)
        {
            std::filesystem::remove_all(Path);
            std::filesystem::create_directories(Path / "games");
            std::filesystem::create_directories(Path / "samples/newGame/src");
            std::ofstream(Path / "samples/newGame/src/mainModule.cpp") << "int main() {}\n";
            std::filesystem::create_directories(Path / "samples/newGame/tests");
            std::ofstream(Path / "samples/newGame/tests/newGameTest.cpp") << "\n";
        }

        std::filesystem::path Path;
    };

    TEST_CASE("NewProjectCopiesTheTemplateAndWritesItsManifest")
    {
        const Root root{"bfrostHubNew"};

        const std::string problem = NewProject(root.Path, "SkyRace");
        std::stringstream manifest;
        manifest << std::ifstream(root.Path / "games/skyRace/game.json").rdbuf();

        CHECK(problem.empty());
        CHECK(manifest.str() ==
              std::format("{{\n    \"name\": \"SkyRace\",\n    \"engine\": \"{}\"\n}}\n", bfrost::VERSION));
        CHECK(std::filesystem::exists(root.Path / "games/skyRace/src/mainModule.cpp"));
        CHECK(std::filesystem::exists(root.Path / "games/skyRace/tests/newGameTest.cpp"));
        REQUIRE((ListProjects(root.Path).size() == 1));
        CHECK(ListProjects(root.Path).front().Name == "skyRace");
    }

    TEST_CASE("NewProjectRefusesBadNamesAndNeverWritesIntoAFolderThatExists")
    {
        const Root root{"bfrostHubRefuse"};
        std::filesystem::create_directories(root.Path / "games/taken");

        const std::string empty = NewProject(root.Path, "");
        const std::string outside = NewProject(root.Path, "../x");
        const std::string digit = NewProject(root.Path, "1st");
        const std::string taken = NewProject(root.Path, "Taken");

        CHECK_FALSE(empty.empty());
        CHECK_FALSE(outside.empty());
        CHECK_FALSE(digit.empty());
        CHECK_FALSE(taken.empty());
        CHECK_FALSE(std::filesystem::exists(root.Path / "games/taken/game.json"));
        CHECK_FALSE(std::filesystem::exists(root.Path / "x"));
    }

    TEST_CASE("OnlyANamedProjectInsideGamesMayGoToTheTrash")
    {
        const Root root{"bfrostHubTrash"};
        NewProject(root.Path, "Jet");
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
        NewProject(root.Path, "Jet");
        const auto hub = bfrost::editor::MakeHub({}, root.Path);
        FakeScreen screen;
        FakeRenderer renderer{screen};
        bfrost::world::World world;

        const bool isTaken = hub->Draw(world, {.FrameSeconds = 0.016F, .Screen = {1280.0F, 720.0F}}, 1, {}, renderer);

        CHECK(isTaken);
    }

}  // namespace
