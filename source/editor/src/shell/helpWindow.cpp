#include "helpWindow.h"

#include <base/version.h>

#include <array>
#include <string_view>

namespace bfrost::editor
{
    namespace
    {
        void Controls()
        {
            constexpr std::array<const char*, 14> lines{
                "Click an entity in the hierarchy to select it; click a group to open it.",
                "Scene tab: click to select; F frames the selection; the wheel moves nearer or away.",
                "Scene tab: hold the right button to look, with WASD, Q and E to fly and Shift to go fast.",
                "Menu Entity: find, select next or previous, create, duplicate, hide, delete.",
                "Drag a number in the properties to change it; double-click to type it.",
                "Q select, W move, E rotate, R scale, in the Scene tab or while paused.",
                "Stop starts the game again and discards edits made since Play.",
                "Cmd+S saves the entities you made; the game may overwrite what it moves itself.",
                "Double-click a folder to open it, or a text or ini file to view it.",
                "Mouse wheel scrolls a panel.",
                "Drag a tab to move a panel, or an edge to resize it.",
                "Click a console level to show or hide it.",
                "Type in a search box to filter; Backspace erases.",
                "Cmd+Z undoes, Shift+Cmd+Z redoes, Cmd+. pauses and plays."};

            for (const char* line : lines)
            {
                ImGui::BulletText("%s", line);
            }
        }

        void About()
        {
            const auto line = [](const char* name, std::string_view value)
            {
                ImGui::Text("%s: %.*s", name, static_cast<int>(value.size()), value.data());
            };

            ImGui::TextUnformatted("Blackfrost editor");
            line("Version", VERSION);
            line("Commit", COMMIT);
            line("Build", BUILD_KIND);
            line("Platform", PLATFORM);
        }
    }  // namespace

    void ShowHelpWindow(const Look& look, HelpPage& page)
    {
        if (page == HelpPage::None)
        {
            return;
        }

        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos({screen.x * 0.5F, screen.y * 0.5F}, ImGuiCond_Always, {0.5F, 0.5F});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {14.0F * look.Scale, 14.0F * look.Scale});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0F);
        bool isOpen = true;
        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDocking |
                                           ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse;
        if (ImGui::Begin(page == HelpPage::About ? "About Blackfrost###help" : "Controls###help", &isOpen, flags))
        {
            if (page == HelpPage::About)
            {
                About();
            }
            else
            {
                Controls();
            }
        }

        ImGui::End();
        ImGui::PopStyleVar(2);
        if (!isOpen)
        {
            page = HelpPage::None;
        }
    }

}  // namespace bfrost::editor
