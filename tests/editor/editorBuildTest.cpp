#include "job.h"

#include <doctest/doctest.h>

#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

namespace
{
    using bfrost::editor::Action;
    using bfrost::editor::CommandFor;
    using bfrost::editor::Job;
    using bfrost::editor::JobState;
    using bfrost::editor::Project;
    using bfrost::editor::ReadProject;

    struct Folder
    {
    public:
        explicit Folder(const char* name) : Path(std::filesystem::temp_directory_path() / name)
        {
            std::filesystem::remove_all(Path);
            std::filesystem::create_directories(Path);
        }

        void Write(const char* file, std::string_view text) const
        {
            std::ofstream(Path / file, std::ios::binary) << text;
        }

        std::filesystem::path Path;
    };

    void Finish(Job& job)
    {
        for (int poll = 0; poll < 500 && job.State() == JobState::Running; ++poll)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            job.Update();
        }
    }

    TEST_CASE("ProjectIsReadOnlyWhenItHoldsAGame")
    {
        const Folder folder{"bfrost build project"};
        folder.Write("editorProject.ini",
                     std::format("[project]\nfolder = {}\ntool = /sdk/bin/bfrostTool\n", folder.Path.string()));

        const Project without = ReadProject(folder.Path);
        folder.Write("game.json", "{}");
        const Project with = ReadProject(folder.Path);

        CHECK(without.Folder.empty());
        CHECK(with.Folder == folder.Path);
        CHECK(with.Tool == "/sdk/bin/bfrostTool");
    }

    TEST_CASE("EachActionIsAListOfArguments")
    {
        const Folder folder{"bfrost build commands"};
        const Project project{.Folder = folder.Path, .Tool = "/sdk/bfrostTool"};

        const std::vector<std::string> test = CommandFor(project, Action::Test, "release");
        const std::vector<std::string> package = CommandFor(project, Action::Package, "debug");
        const std::vector<std::string> unpackaged = CommandFor(project, Action::Run, "debug");
        std::filesystem::create_directories(folder.Path / "dist" / "Jet.app");
        const std::vector<std::string> run = CommandFor(project, Action::Run, "debug");

        CHECK(test == std::vector<std::string>{"/sdk/bfrostTool", "test", folder.Path.string(), "--config", "release"});
        CHECK(package == std::vector<std::string>{"/sdk/bfrostTool", "package", folder.Path.string()});
        CHECK(unpackaged.empty());
        CHECK(run == std::vector<std::string>{(folder.Path / "dist/Jet.app/Contents/MacOS/Jet").string()});
        CHECK(CommandFor({}, Action::Test, "debug").empty());
    }

#if !defined(__EMSCRIPTEN__)
    TEST_CASE("JobKeepsTheNewestLinesAndSaysHowItEnded")
    {
        Job job;

        job.Start({"printf", "one\\ntwo\\n\\033[31mthree"}, 3);
        Finish(job);

        CHECK(job.State() == JobState::Done);
        CHECK(job.Text() == "two\n [31mthree\nFinished with exit code 0.\n");
    }

#endif

    TEST_CASE("JobFailsOnABadExitAMissingProgramAndAStop")
    {
        Job failing;
        Job missing;
        Job stopped;

        failing.Start({"false"}, 10);
        Finish(failing);
        missing.Start({"bfrost-no-such-program"}, 10);
        stopped.Start({"sleep", "30"}, 10);
        stopped.Stop();

        CHECK(failing.State() == JobState::Failed);
        CHECK(missing.State() == JobState::Failed);
        CHECK(stopped.State() == JobState::Failed);
    }

}  // namespace
