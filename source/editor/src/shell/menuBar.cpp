#include "bars.h"

#include <base/diagnostics/log.h>
#include <base/version.h>

#include <imgui_internal.h>

#include <initializer_list>

namespace bfrost::editor
{
    namespace
    {
        void Logo(const Look& look, ImDrawList& list, ImVec2 at)
        {
            const f32 unit = look.Scale * 0.1F;
            const auto point = [&](f32 x, f32 y)
            {
                return ImVec2{at.x + x * unit, at.y + y * unit};
            };

            list.AddRectFilled(at, point(200.0F, 200.0F), Paint(0x050C16), 44.0F * unit);
            list.AddQuadFilled(point(42, 44), point(84, 112), point(80, 160), point(32, 112), Paint(0x7CC8F2));
            list.AddQuadFilled(point(158, 44), point(168, 112), point(120, 160), point(116, 112), Paint(0x7CC8F2));
            list.AddQuadFilled(point(100, 14), point(140, 112), point(100, 188), point(60, 112), Paint(0xFFFFFF));
            list.AddQuad(point(100, 14), point(140, 112), point(100, 188), point(60, 112), Paint(0x050C16),
                         10.0F * unit);
        }

        template <typename Content>
        void Menu(const Look& look, const char* name, Content&& content)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {8.0F * look.Scale, 8.0F * look.Scale});
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {18.0F * look.Scale, 6.0F * look.Scale});
            if (ImGui::BeginMenu(name))
            {
                ImDrawList& list = *ImGui::GetWindowDrawList();
                const ImVec2 at = ImGui::GetWindowPos();
                const ImVec2 size = ImGui::GetWindowSize();
                list.PushClipRectFullScreen();
                Shadow(look, list, {at, {at.x + size.x, at.y + size.y}}, 7.0F * look.Scale);
                list.PopClipRect();
                content();
                ImGui::EndMenu();
            }

            ImGui::PopStyleVar(2);
        }

        void NotBuiltItems(std::initializer_list<const char*> names)
        {
            for (const char* name : names)
            {
                ImGui::MenuItem(name, nullptr, false, false);
                NotBuiltTip();
            }
        }

        void Item(const char* name, Command command, Command& chosen, bool isEnabled = true, const char* keys = nullptr)
        {
            if (ImGui::MenuItem(name, keys, false, isEnabled))
            {
                chosen = command;
            }
        }

        void FileItems(const MenuState& state, Command& chosen)
        {
            Item("Reload editor settings", Command::ReloadSettings, chosen);
            Item("Save current layout", Command::SaveLayout, chosen);
            Tooltip("Writes config/editorLayout.ini, read after editor.ini and editorUser.ini");
            Item("Forget saved layout", Command::ForgetLayout, chosen);
            Item("Copy assets folder path", Command::CopyAssetsPath, chosen);
            Item("Open project in my code editor", Command::OpenProjectCode, chosen, state.HasProject);
            ImGui::Separator();
            Item("Open scene", Command::OpenScene, chosen, state.HasProject);
            Tooltip("Reads scenes/main.scene again: what is not saved is lost");
            Item("Save scene", Command::SaveScene, chosen, state.HasProject, "Cmd+S");
            ImGui::Separator();
            Item("Quit", Command::Quit, chosen);
        }

        void EditItems(const MenuState& state, Command& chosen)
        {
            Item("Undo", Command::Undo, chosen, state.CanUndo, "Cmd+Z");
            Item("Redo", Command::Redo, chosen, state.CanRedo, "Shift+Cmd+Z");
            ImGui::Separator();
            Item("Settings", Command::ShowSettings, chosen);
            ImGui::Separator();
            Item("Copy entity name", Command::CopyEntityName, chosen, state.HasEntity);
            Item("Copy transform", Command::CopyTransform, chosen, state.HasTransform);
            Item("Copy mesh name", Command::CopyMeshName, chosen, state.HasMesh);
        }

        void ViewItems(const MenuState& state)
        {
            constexpr std::array<const char*, PANEL_COUNT> names{"Hierarchy",       "Properties", "Scene",     "Game",
                                                                 "Content browser", "Console",    "Statistics"};
            for (usize panel = 0; panel < PANEL_COUNT; ++panel)
            {
                ImGui::MenuItem(names[panel], nullptr, &state.Shown[panel]);
            }

            ImGui::Separator();
            ImGui::MenuItem("Toolbar", nullptr, &state.Layout.HasToolbar);
            ImGui::MenuItem("Status bar", nullptr, &state.Layout.HasStatusBar);
        }

        void EntityItems(const MenuState& state, Command& chosen)
        {
            Item("Find by name", Command::FindEntity, chosen);
            Item("Select next", Command::SelectNext, chosen);
            Item("Select previous", Command::SelectPrevious, chosen);
            Item("Copy name", Command::CopyEntityName, chosen, state.HasEntity);
            ImGui::Separator();
            Item("Create box", Command::CreateEntity, chosen);
            Item("Duplicate", Command::DuplicateEntity, chosen, state.HasEntity);
            Item("Show or hide", Command::ToggleVisibility, chosen, state.HasMesh);
            Item("Delete", Command::DeleteEntity, chosen, state.IsMadeHere);
            Tooltip("Only an entity made in the editor can be deleted: the game keeps its own");
            Item("Unparent", Command::Unparent, chosen, state.HasParent);
            Tooltip("Drag a row onto another in the Hierarchy to set a parent: both must be made here");
            ImGui::Separator();
            Item("Frame selection", Command::FrameSelection, chosen, state.HasTransform, "F");
        }

        void LogLevelItems()
        {
            constexpr std::array<const char*, 4> names{"Everything", "Information", "Warnings", "Errors"};
            constexpr std::array<LogLevel, 4> levels{LogLevel::Trace, LogLevel::Info, LogLevel::Warn, LogLevel::Error};
            Log& log = Log::Instance();
            for (usize channel = 0; channel < CHANNEL_NAMES.size(); ++channel)
            {
                if (!ImGui::BeginMenu(std::string(CHANNEL_NAMES[channel]).c_str()))
                {
                    continue;
                }

                const auto at = static_cast<Channel>(channel);
                for (usize level = 0; level < levels.size(); ++level)
                {
                    const bool isCurrent =
                        log.IsEnabled(at, levels[level]) && (level == 0 || !log.IsEnabled(at, levels[level - 1]));
                    if (ImGui::MenuItem(names[level], nullptr, isCurrent))
                    {
                        log.SetLevel(at, levels[level]);
                    }
                }

                ImGui::EndMenu();
            }
        }

        void BuildItems(const MenuState& state, Command& chosen)
        {
            Item("Build and package screen", Command::BuildScreen, chosen);
            Item("Build and test", Command::BuildAndTest, chosen, state.HasProject);
            Item("Package for Mac", Command::Package, chosen, state.HasProject);
            Item("Run packaged game", Command::RunPackaged, chosen, state.HasProject);
            Item("Stop build", Command::StopBuild, chosen, state.IsBuilding);
        }

        void RunItems(const Look& look, const MenuState& state, Command& chosen)
        {
            Item("Play", Command::Play, chosen, state.IsPaused, "Cmd+.");
            Item("Pause", Command::Pause, chosen, !state.IsPaused, "Cmd+.");
            Item("Step", Command::Step, chosen, state.IsPaused);
            Item("Stop", Command::Stop, chosen, !state.IsStopped);
            ImGui::Separator();
            BuildItems(state, chosen);
            ImGui::Separator();
            ImGui::SetNextItemWidth(120.0F * look.Scale);
            ImGui::SliderFloat("Game volume", &state.Volume, 0.0F, 1.0F, "%.2f", ImGuiSliderFlags_AlwaysClamp);
            if (ImGui::BeginMenu("Log level"))
            {
                LogLevelItems();
                ImGui::EndMenu();
            }
        }

        void ShowMenus(const Look& look, const MenuState& state, Command& chosen)
        {
            Menu(look, "File", [&] { FileItems(state, chosen); });
            Menu(look, "Edit", [&] { EditItems(state, chosen); });
            Menu(look, "View", [&] { ViewItems(state); });
            Menu(look, "Entity", [&] { EntityItems(state, chosen); });
            Menu(look, "Run", [&] { RunItems(look, state, chosen); });
            Menu(look, "Window",
                 [&]
                 {
                     Item("Show statistics", Command::ShowStatistics, chosen);
                     Item("Show all panels", Command::ShowAllPanels, chosen);
                     Item("Reset layout", Command::ResetLayout, chosen);
                 });

            Menu(look, "Help",
                 [&]
                 {
                     Item("Controls", Command::ShowControls, chosen);
                     Item("About Blackfrost", Command::ShowAbout, chosen);
                     NotBuiltItems({"Guide"});
                 });
        }
    }  // namespace

    Command ShowMenuBar(const Look& look, const std::string& title, const MenuState& state)
    {
        Command chosen = Command::None;
        const f32 height = look.Sizes.MenuHeight * look.Scale;
        const f32 line = ImGui::GetFontSize();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {10.0F * look.Scale, 0.0F});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0F);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {4.0F, (height - line) * 0.5F});
        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_MenuBar;
        if (ImGui::BeginViewportSideBar("##menu", nullptr, ImGuiDir_Up, height, flags) && ImGui::BeginMenuBar())
        {
            ImDrawList& list = *ImGui::GetWindowDrawList();
            Logo(look, list, {10.0F * look.Scale, (height - 20.0F * look.Scale) * 0.5F});
            ImGui::SetCursorPosX(44.0F * look.Scale);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {10.0F * look.Scale, 0.0F});
            ShowMenus(look, state, chosen);
            ImGui::PopStyleVar();

            const f32 width = ImGui::GetWindowWidth();
            const f32 top = (height - line) * 0.5F;
            Write(look, list, {(width - TextWidth(look, title.c_str())) * 0.5F, top}, look.Colours.Text, title.c_str());
            const std::string build = std::string(BUILD_KIND) + " build";
            Write(look, list, {width - TextWidth(look, build.c_str(), look.Small) - 10.0F * look.Scale, top},
                  look.Colours.Dim, build.c_str(), look.Small);
            ImGui::EndMenuBar();
        }

        ImGui::End();
        ImGui::PopStyleVar(3);
        return chosen;
    }

}  // namespace bfrost::editor
