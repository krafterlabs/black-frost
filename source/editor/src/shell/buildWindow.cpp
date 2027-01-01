#include "buildWindow.h"

#include <array>
#include <format>

namespace bfrost::editor
{
    namespace
    {
        constexpr std::array<const char*, 2> KINDS{"debug", "release"};

        const char* StateName(JobState state)
        {
            constexpr std::array<const char*, 4> names{"Ready", "Running", "Done", "Failed"};
            return names[static_cast<usize>(state)];
        }
    }  // namespace

    void BuildWindow::Load(const std::filesystem::path& settingsFolder)
    {
        Game = ReadProject(settingsFolder);
    }

    void BuildWindow::Open()
    {
        IsOpen = true;
        IsWanted = true;
    }

    bool BuildWindow::HasProject() const
    {
        return !Game.Folder.empty();
    }

    bool BuildWindow::IsBusy() const
    {
        return Running.State() == JobState::Running;
    }

    const std::filesystem::path& BuildWindow::ProjectFolder() const
    {
        return Game.Folder;
    }

    void BuildWindow::Start(Action action, usize lines)
    {
        Open();
        const std::vector<std::string> command = CommandFor(Game, action, KINDS[static_cast<usize>(Kind)]);
        if (!Running.Start(command, lines) && command.empty())
        {
            Running.Start({"echo", "Package the game first."}, lines);
        }
    }

    void BuildWindow::Run(Command command, usize lines)
    {
        if (command == Command::BuildScreen)
        {
            Open();
        }
        else if (command == Command::StopBuild)
        {
            Stop();
        }
        else
        {
            const Action action = command == Command::BuildAndTest ? Action::Test
                                  : command == Command::Package    ? Action::Package
                                                                   : Action::Run;
            Start(action, lines);
        }
    }

    void BuildWindow::OpenProject(const CodeProgram& code)
    {
        Open();
        OpenCode(code, ProjectFolder(), 1);
    }

    void BuildWindow::Stop()
    {
        Running.Stop();
    }

    void BuildWindow::ShowActions(usize lines, std::string& clipboard)
    {
        const bool isBusy = Running.State() == JobState::Running;
        ImGui::BeginDisabled(isBusy || !HasProject());
        if (ImGui::Button("Build and test"))
        {
            Start(Action::Test, lines);
        }

        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7.0F);
        ImGui::Combo("##kind", &Kind, "debug\0release\0");
        ImGui::SameLine();
        if (ImGui::Button("Package for Mac"))
        {
            Start(Action::Package, lines);
        }

        ImGui::SameLine();
        if (ImGui::Button("Run packaged game"))
        {
            Start(Action::Run, lines);
        }

        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!isBusy);
        if (ImGui::Button("Stop"))
        {
            Stop();
        }

        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Copy log"))
        {
            clipboard = Running.Text();
        }

        ImGui::SameLine();
        ImGui::BeginDisabled();
        ImGui::Button("Package for web");
        ImGui::EndDisabled();
        NotBuiltTip();
    }

    void BuildWindow::OpenCode(const CodeProgram& code, const std::filesystem::path& file, u32 line)
    {
        const std::filesystem::path full = file.is_absolute() ? file : Game.Folder / file;
        const std::vector<std::string> command = CodeCommand(code, full, line);
        Editor.Detach();
        if (command.empty())
        {
            Notice = code.Program.empty() ? "Set your code editor in Edit, Settings, Editor."
                                          : "That file is not on this computer.";
        }
        else
        {
            Notice = Editor.Start(command) ? "" : "Your code editor could not be started.";
        }
    }

    void BuildWindow::ShowProblems(const Look& look, const CodeProgram& code)
    {
        if (!Notice.empty())
        {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(Paint(look.Colours.Warning)), "%s", Notice.c_str());
        }

        std::vector<Problem> problems;
        for (const std::string& line : Running.Lines())
        {
            if (std::optional<Problem> problem = ParseProblem(line))
            {
                problems.push_back(std::move(*problem));
            }
        }

        if (problems.empty())
        {
            return;
        }

        ImGui::Text("Problems: %d (double-click to open)", static_cast<int>(problems.size()));
        if (ImGui::BeginChild("problems", {0.0F, ImGui::GetTextLineHeightWithSpacing() * 6.0F},
                              ImGuiChildFlags_Borders))
        {
            for (usize at = 0; at < problems.size(); ++at)
            {
                const Problem& problem = problems[at];
                const std::string row = std::format("{}  {}:{}  {}###{}", problem.IsError ? "error" : "warning",
                                                    std::filesystem::path(problem.File).filename().string(),
                                                    problem.Line, problem.Message, at);
                if (ImGui::Selectable(row.c_str(), false, ImGuiSelectableFlags_AllowDoubleClick) &&
                    ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                {
                    OpenCode(code, problem.File, problem.Line);
                }
            }
        }

        ImGui::EndChild();
    }

    void BuildWindow::ShowLog(const Look& look) const
    {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Paint(look.Colours.Field));
        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        if (ImGui::BeginChild("log", {0.0F, 0.0F}, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar))
        {
            const bool isAtEnd = ImGui::GetScrollY() >= ImGui::GetScrollMaxY();
            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(Running.Lines().size()));
            while (clipper.Step())
            {
                for (int line = clipper.DisplayStart; line < clipper.DisplayEnd; ++line)
                {
                    ImGui::TextUnformatted(Running.Lines()[static_cast<usize>(line)].c_str());
                }
            }

            if (isAtEnd && Running.State() == JobState::Running)
            {
                ImGui::SetScrollHereY(1.0F);
            }
        }

        ImGui::EndChild();
        ImGui::PopStyleColor();
    }

    bool BuildWindow::Show(const Look& look, usize lines, const CodeProgram& code, std::string& clipboard)
    {
        Running.Update();
        std::string ignored;
        Editor.Poll(ignored);
        if (!IsOpen)
        {
            return false;
        }

        const ImGuiViewport& screen = *ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(screen.WorkPos);
        ImGui::SetNextWindowSize(screen.WorkSize);
        if (IsWanted)
        {
            ImGui::SetNextWindowFocus();
            IsWanted = false;
        }

        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoCollapse |
                                           ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                                           ImGuiWindowFlags_NoSavedSettings;
        if (ImGui::Begin("Build and package###build", &IsOpen, flags))
        {
            if (!HasProject())
            {
                ImGui::TextUnformatted("No project is known. Open the editor with ./bfrost edit GAME=<name>.");
            }

            ShowActions(lines, clipboard);
            ImGui::TextDisabled("%s", StateName(Running.State()));
            ShowProblems(look, code);
            ShowLog(look);
        }

        ImGui::End();
        return true;
    }

}  // namespace bfrost::editor
