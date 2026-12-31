#include "editorWindow.h"

#include "imgui/host.h"
#include "imgui/icons.h"
#include "imgui/theme.h"
#include "outline.h"
#include "panels/contentBrowser.h"
#include "panels/debugPanel.h"
#include "panels/hierarchy.h"
#include "panels/logPanel.h"
#include "panels/properties.h"
#include "panels/viewport.h"
#include "shell/bars.h"
#include "shell/dock.h"

#include <application/commands.h>

#include <imgui.h>

#include <algorithm>
#include <filesystem>
#include <system_error>
#include <utility>

namespace bfrost::editor
{
    namespace
    {
        constexpr const char* FONT_FILE = "fonts/Roboto-Medium.ttf";
        constexpr const char* ICON_FILE = "fonts/fa-solid-900.ttf";
        constexpr f32 STEP_SECONDS = 1.0F / 60.0F;

        void LoadFonts()
        {
            std::error_code unreadable;
            ImFontAtlas& fonts = *ImGui::GetIO().Fonts;
            if (!std::filesystem::exists(FONT_FILE, unreadable))
            {
                return;
            }

            fonts.AddFontFromFileTTF(FONT_FILE);
            if (std::filesystem::exists(ICON_FILE, unreadable))
            {
                ImFontConfig merged;
                merged.MergeMode = true;
                fonts.AddFontFromFileTTF(ICON_FILE, 0.0F, &merged);
            }
        }

        class ImguiEditor final : public Editor
        {
        public:
            explicit ImguiEditor(const EditorSettings& settings)
                : Settings(settings),
                  Style(ApplyTheme(ImGui::GetStyle(), Settings)),
                  History(settings.UndoSteps)
            {
                ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly = true;
                LoadFonts();
                CloseHidden();
            }

            Extent2 PictureSize(Vec2 screen) const override
            {
                const Vec2 room = Room.x > 0.0F ? Room
                                                : Vec2{screen.x * (1.0F - Settings.Layout.LeftWidth),
                                                       screen.y * (1.0F - Settings.Layout.BottomHeight)};
                return {static_cast<u32>(std::max(std::min(room.x, screen.x), 1.0F)),
                        static_cast<u32>(std::max(std::min(room.y, screen.y), 1.0F))};
            }

            world::EntityId Selected() const override
            {
                return Entities.Selected();
            }

            bool IsTyping() const override
            {
                return IsTextWanted || IsCommandHeld;
            }

            std::optional<f32> UpdateSeconds(f32 elapsed) override
            {
                if (!IsPaused)
                {
                    return elapsed;
                }

                if (!std::exchange(IsStepAsked, false))
                {
                    return std::nullopt;
                }

                return STEP_SECONDS;
            }

            bool Draw(world::World& world, const application::DebugReport& report, u32 picture,
                      const application::DebugPointer& pointer, renderer::Renderer& renderer) override
            {
                Statistics.Record(report.FrameSeconds);
                Layer.Begin(pointer, report.Screen, report.FrameSeconds);
                ReadShortcuts(pointer);
                ShowBars(world);
                Docks.Show(Style);
                IsOverPicture = false;
                ShowPanels(world, report, picture);
                Run(world);
                IsTextWanted = ImGui::GetIO().WantTextInput;
                const bool isDragging = ImGui::IsAnyItemActive();
                return Layer.End(renderer) && (!IsOverPicture || isDragging);
            }

        private:
            void CloseHidden()
            {
                Shown.fill(true);
                for (const PanelId panel : Settings.Layout.Hidden)
                {
                    Shown[static_cast<usize>(panel)] = false;
                }
            }

            void ReadShortcuts(const application::DebugPointer& pointer)
            {
                const bool isUndo = pointer.IsCommandDown && pointer.IsUndoDown;
                const bool isPause = pointer.IsCommandDown && pointer.IsPauseDown;
                if (isUndo && !WasUndo && !IsTextWanted)
                {
                    Take(pointer.IsShiftDown ? Action::Redo : Action::Undo);
                }

                if (isPause && !WasPause)
                {
                    IsPaused = !IsPaused;
                }

                WasUndo = isUndo;
                WasPause = isPause;
                IsCommandHeld = pointer.IsCommandDown;
            }

            void Take(Action action)
            {
                switch (action)
                {
                case Action::Undo:
                case Action::Redo:
                    Request = action;
                    break;
                case Action::Resume:
                    IsPaused = false;
                    break;
                case Action::Pause:
                    IsPaused = true;
                    break;
                case Action::Step:
                    IsStepAsked = true;
                    break;
                case Action::ResetLayout:
                    CloseHidden();
                    Room = {0.0F, 0.0F};
                    Docks.Rebuild();
                    break;
                case Action::None:
                    break;
                }
            }

            void Run(world::World& world)
            {
                History.Apply(world);
                const Action request = std::exchange(Request, Action::None);
                if (request == Action::Undo)
                {
                    History.Undo(world);
                }
                else if (request == Action::Redo)
                {
                    History.Redo(world);
                }
                else
                {
                    return;
                }

                Entities.Invalidate();
            }

            void ShowBars(world::World& world)
            {
                const BarState state{.IsPaused = IsPaused, .CanUndo = History.CanUndo(), .CanRedo = History.CanRedo()};
                const Action fromMenu = ShowMenuBar(Style, Settings.Title, Shown, state);
                const Action fromToolbar =
                    Settings.Layout.HasToolbar ? ShowToolbar(Style, state) : Action::None;
                if (Settings.Layout.HasStatusBar)
                {
                    const world::EntityId picked = Entities.Selected();
                    ShowStatusBar(Style, world.IsAlive(picked) ? NameOf(world, picked) : std::string(), IsPaused);
                }

                Take(fromMenu);
                Take(fromToolbar);
            }

            template <typename Content>
            void Panel(PanelId panel, Content&& content, bool isBuilt = true)
            {
                Dock::Panel(Style, TitleOf(panel), Shown[static_cast<usize>(panel)], std::forward<Content>(content),
                            isBuilt);
            }

            void ShowPanels(world::World& world, const application::DebugReport& report, u32 picture)
            {
                Panel(PanelId::Hierarchy, [&] { Entities.Show(Style, world, report.FrameSeconds); });
                Panel(PanelId::Properties, [&] { Inspector.Show(Style, world, Entities.Selected(), History); });
                Panel(PanelId::Scene, [] { ImGui::TextDisabled("  The Scene view is not built yet."); }, false);
                Panel(PanelId::Game, [&] { ShowGame(world, report, picture); });
                Panel(PanelId::Content, [&] { Browser.Show(Style, Settings.Title); });
                Panel(PanelId::Console, [&] { Messages.Show(Style); });
                Panel(PanelId::Statistics, [&] { ShowStatistics(report); });
            }

            void ShowGame(const world::World& world, const application::DebugReport& report, u32 picture)
            {
                const ImVec2 room = ImGui::GetContentRegionAvail();
                Room = {room.x, room.y};
                const FrameFigures figures{.FramesPerSecond = ImGui::GetIO().Framerate,
                                           .Entities = world.Size(),
                                           .Draws = report.Graphics.Meshes + report.Graphics.Boxes};
                IsOverPicture = ShowViewport(Style, picture, figures);
            }

            void ShowStatistics(const application::DebugReport& report) const
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {10.0F * Style.Scale, 6.0F * Style.Scale});
                if (ImGui::BeginChild("figures", {0.0F, 0.0F}, ImGuiChildFlags_AlwaysUseWindowPadding))
                {
                    Statistics.Show(report);
                }

                ImGui::EndChild();
                ImGui::PopStyleVar();
            }

        private:
            Host Layer;
            EditorSettings Settings;
            Look Style;
            PanelSwitches Shown{};
            Dock Docks;
            Hierarchy Entities;
            Properties Inspector;
            application::Commands History;
            Action Request = Action::None;
            ContentBrowser Browser;
            LogPanel Messages;
            DebugPanel Statistics;
            Vec2 Room{0.0F, 0.0F};
            bool IsOverPicture = false;
            bool IsTextWanted = false;
            bool IsPaused = false;
            bool IsStepAsked = false;
            bool IsCommandHeld = false;
            bool WasUndo = false;
            bool WasPause = false;
        };
    }  // namespace

    std::unique_ptr<Editor> MakeEditor(const EditorSettings& settings)
    {
        return std::make_unique<ImguiEditor>(settings);
    }

}  // namespace bfrost::editor
