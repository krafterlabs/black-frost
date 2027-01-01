#include "problems.h"
#include "settingsFile.h"
#include "settingsForm.h"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace
{
    using bfrost::editor::CodeCommand;
    using bfrost::editor::CodeProgram;
    using bfrost::editor::LoadEditorSettings;
    using bfrost::editor::ParseProblem;
    using bfrost::editor::Problem;

    TEST_CASE("CompilerLinesGiveTheFileAndLine")
    {
        const Problem error = ParseProblem("/game/src/jet.cpp:12:7: error: expected ';'").value_or(Problem{});
        const Problem warning = ParseProblem("/game/src/a b.cpp:3: warning: unused").value_or(Problem{});

        CHECK(error.File == "/game/src/jet.cpp");
        CHECK(error.Line == 12);
        CHECK(error.IsError);
        CHECK(error.Message == "expected ';'");
        CHECK(warning.File == "/game/src/a b.cpp");
        CHECK(warning.Line == 3);
        CHECK_FALSE(warning.IsError);
    }

    TEST_CASE("OtherLinesAreNotProblems")
    {
        CHECK_FALSE(ParseProblem("").has_value());
        CHECK_FALSE(ParseProblem("ninja: build stopped: error: x").has_value());
        CHECK_FALSE(ParseProblem(":1:2: error: no file").has_value());
        CHECK_FALSE(ParseProblem("jet.cpp:99999999999: error: too far").has_value());
    }

    TEST_CASE("CodeCommandKeepsAPathWithSpacesAsOneArgument")
    {
        const std::filesystem::path file = std::filesystem::temp_directory_path() / "bfrost code file;x.cpp";
        std::ofstream(file) << "int x;";
        const CodeProgram code{.Program = "code", .Arguments = "-g  {file}:{line}"};

        const std::vector<std::string> command = CodeCommand(code, file, 7);

        CHECK(command == std::vector<std::string>{"code", "-g", file.string() + ":7"});
        CHECK(CodeCommand(code, file.parent_path(), 1) ==
              std::vector<std::string>{"code", file.parent_path().string()});
    }

    TEST_CASE("CodeCommandRefusesNoProgramAndAFileThatIsNotThere")
    {
        const std::filesystem::path there = std::filesystem::temp_directory_path();
        const CodeProgram code{.Program = "code"};

        CHECK(CodeCommand({}, there, 1).empty());
        CHECK(CodeCommand(code, "--wait", 1).empty());
        CHECK(CodeCommand(code, there / "bfrost-no-such-file", 1).empty());
    }

    TEST_CASE("CodeProgramIsReadOnlyFromThePersonsOwnFiles")
    {
        const std::filesystem::path folder = std::filesystem::temp_directory_path() / "bfrostCodeSettings";
        std::filesystem::remove_all(folder);
        std::filesystem::create_directories(folder);
        std::ofstream(folder / "editor.ini") << "[code]\nprogram = theirs\n";

        const std::string fromProject = LoadEditorSettings(folder).Code.Program;
        std::ofstream(folder / "editorUser.ini") << "[code]\nprogram = mine\narguments = -n {file}\n";
        const CodeProgram own = LoadEditorSettings(folder).Code;

        CHECK(fromProject.empty());
        CHECK(own.Program == "mine");
        CHECK(own.Arguments == "-n {file}");
    }

}  // namespace
