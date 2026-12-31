#include "buildWindow.h"

#include <array>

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

    void BuildWindow::Start(Action action, usize lines)
    {
        Open();
        const std::vector<std::string> command = CommandFor(Game, action, KINDS[static_cast<usize>(Kind)]);
        if (!Running.Start(command, lines) && command.empty())
        {
            Running.Start({"echo", "Package the game first."}, lines);
        }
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

    bool BuildWindow::Show(const Look& look, usize lines, std::string& clipboard)
    {
        Running.Update();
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
            ShowLog(look);
        }

        ImGui::End();
        return true;
    }

}  // namespace bfrost::editor
