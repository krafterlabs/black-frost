#include "editorWindow.h"

#include "imgui/fonts.h"
#include "imgui/host.h"
#include "imgui/icons.h"
#include "imgui/theme.h"
#include "names.h"
#include "outline.h"
#include "panels/contentBrowser.h"
#include "panels/debugPanel.h"
#include "panels/hierarchy.h"
#include "panels/logPanel.h"
#include "panels/moveGizmo.h"
#include "panels/properties.h"
#include "panels/textViewer.h"
#include "panels/viewport.h"
#include "playback.h"
#include "sceneEdits.h"
#include "settingsFile.h"
#include "shell/bars.h"
#include "shell/buildWindow.h"
#include "shell/dock.h"
#include "shell/helpWindow.h"
#include "shell/settingsWindow.h"

#include <base/diagnostics/log.h>
#include <base/diagnostics/logMacros.h>

#include <imgui.h>

#include <algorithm>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

namespace bfrost::editor
{
    namespace
    {
        class ImguiEditor final : public Editor
        {
        public:
            explicit ImguiEditor(const EditorSettings& settings)
                : Settings(settings),
                  Style(ApplyTheme(ImGui::GetStyle(), Settings)),
                  Edits(settings.UndoSteps)
            {
                ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly = true;
                LoadFonts();
                CloseHidden();
                Builder.Load(Settings.Folder);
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
                return Running.UpdateSeconds(elapsed);
            }

            void Run(Command command) override
            {
                Waiting = command;
            }

            application::EditorRequests TakeRequests() override
            {
                return std::exchange(Requests, {});
            }

            bool Draw(world::World& world, const application::DebugReport& report, u32 picture,
                      const application::DebugPointer& pointer, renderer::Renderer& renderer) override
            {
                Statistics.Record(report.FrameSeconds);
                Layer.Begin(pointer, report.Screen, report.FrameSeconds);
                ReadKeys(pointer);
                ShowBars(world);
                Docks.Show(Style);
                IsOverPicture = false;
                IsOnGizmo = false;
                ShowPanels(world, report, picture);
                Viewer.Show(Style, Docks.Centre());
                ShowHelpWindow(Style, Help);
                ShowBuild();
                if (const Command chosen = Preferences.Show(Style); chosen != Command::None)
                {
                    Waiting = chosen;
                }

                Execute(std::exchange(Waiting, Command::None), world, report);
                Edits.Apply(world, Entities);
                IsTextWanted = ImGui::GetIO().WantTextInput;
                const bool isDragging = ImGui::IsAnyItemActive();
                const bool isOverEditor = Layer.End(renderer) && (!IsOverPicture || isDragging);
                return isOverEditor || IsOnGizmo;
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

            void ReadKeys(const application::DebugPointer& pointer)
            {
                Choose(Running.ReadKeys(pointer, IsTextWanted));
                IsCommandHeld = pointer.IsCommandDown;
            }

            void ShowBars(world::World& world)
            {
                const world::EntityId picked = Entities.Selected();
                const bool isAlive = world.IsAlive(picked);
                const f32 volume = Settings.Volume;
                const MenuState state{.Shown = Shown,
                                      .Layout = Settings.Layout,
                                      .Volume = Settings.Volume,
                                      .HasEntity = isAlive,
                                      .HasTransform = isAlive && world.Find<Transform>(picked) != nullptr,
                                      .HasMesh = isAlive && world.Find<world::Shape>(picked) != nullptr,
                                      .IsMadeHere = isAlive && Edits.IsMade(picked),
                                      .HasProject = Builder.HasProject(),
                                      .IsBuilding = Builder.IsBusy(),
                                      .IsPaused = Running.IsPaused(),
                                      .CanUndo = Edits.Queue().CanUndo(),
                                      .CanRedo = Edits.Queue().CanRedo()};
                Choose(ShowMenuBar(Style, Settings.Title, state));
                if (volume != Settings.Volume)
                {
                    Requests.Volume = Settings.Volume;
                }

                if (Settings.Layout.HasToolbar)
                {
                    Choose(ShowToolbar(Style, state));
                }

                if (Settings.Layout.HasStatusBar)
                {
                    ShowStatusBar(Style, isAlive ? NameOf(world, picked) : std::string(), Running.IsPaused());
                }
            }

            void Choose(Command chosen)
            {
                if (chosen != Command::None)
                {
                    Waiting = chosen;
                }
            }

            void Execute(Command command, world::World& world, const application::DebugReport& report)
            {
                switch (command)
                {
                case Command::ReloadSettings:
                    Reload();
                    break;
                case Command::SaveLayout:
                    SaveShownLayout();
                    break;
                case Command::ForgetLayout:
                    ForgetLayout(Settings.Folder);
                    Reload();
                    break;
                case Command::CopyAssetsPath:
                {
                    std::error_code unknown;
                    Requests.Clipboard = std::filesystem::absolute("assetsSrc", unknown).string();
                    break;
                }

                case Command::Quit:
                    Requests.IsQuitting = true;
                    break;
                case Command::CopyEntityName:
                case Command::CopyTransform:
                case Command::CopyMeshName:
                    Copy(command, world, report);
                    break;
                case Command::ResetLayout:
                    Reset();
                    break;
                case Command::ShowAllPanels:
                    Shown.fill(true);
                    break;
                case Command::ShowStatistics:
                    Reveal(PanelId::Statistics);
                    break;
                case Command::FindEntity:
                    Reveal(PanelId::Hierarchy);
                    Entities.Find();
                    break;
                case Command::Undo:
                case Command::Redo:
                case Command::SelectNext:
                case Command::SelectPrevious:
                case Command::CreateEntity:
                case Command::DuplicateEntity:
                case Command::DeleteEntity:
                case Command::ToggleVisibility:
                    Edits.Change(command, world, Entities, report.CameraTarget);
                    break;
                case Command::ShowControls:
                case Command::ShowAbout:
                    Help = command == Command::ShowControls ? HelpPage::Controls : HelpPage::About;
                    break;
                case Command::ShowSettings:
                    Preferences.Open(Settings.Folder);
                    break;
                case Command::WideLayout:
                    ApplyWideLayout();
                    break;
                case Command::OpenProjectCode:
                    Builder.Open();
                    Builder.OpenCode(Settings.Code, Builder.ProjectFolder(), 1);
                    break;
                case Command::BuildScreen:
                case Command::BuildAndTest:
                case Command::Package:
                case Command::RunPackaged:
                case Command::StopBuild:
                    Build(command);
                    break;
                case Command::Play:
                case Command::Pause:
                case Command::Step:
                case Command::None:
                    Running.Run(command);
                    break;
                }
            }

            void SaveShownLayout()
            {
                LayoutSettings layout = Docks.Measured(Settings.Layout);
                layout.Hidden.clear();
                for (usize panel = 0; panel < PANEL_COUNT; ++panel)
                {
                    if (!Shown[panel])
                    {
                        layout.Hidden.push_back(static_cast<PanelId>(panel));
                    }
                }

                SaveLayout(Settings.Folder, layout);
            }

            void ShowBuild()
            {
                std::string copied;
                Builder.Show(Style, Settings.LogLines, Settings.Code, copied);
                if (!copied.empty())
                {
                    Requests.Clipboard = std::move(copied);
                }
            }

            void Build(Command command)
            {
                if (command == Command::BuildScreen)
                {
                    Builder.Open();
                }
                else if (command == Command::StopBuild)
                {
                    Builder.Stop();
                }
                else
                {
                    const Action action = command == Command::BuildAndTest ? Action::Test
                                          : command == Command::Package    ? Action::Package
                                                                           : Action::Run;
                    Builder.Start(action, Settings.LogLines);
                }
            }

            void ApplyWideLayout()
            {
                CloseHidden();
                for (const PanelId panel :
                     {PanelId::Properties, PanelId::Content, PanelId::Console, PanelId::Statistics})
                {
                    Shown[static_cast<usize>(panel)] = false;
                }

                SaveShownLayout();
            }

            void Copy(Command command, world::World& world, const application::DebugReport& report)
            {
                const world::EntityId picked = Entities.Selected();
                if (!world.IsAlive(picked))
                {
                    return;
                }

                if (command == Command::CopyEntityName)
                {
                    Requests.Clipboard = NameOf(world, picked);
                }
                else if (const Transform* transform = world.Find<Transform>(picked);
                         transform != nullptr && command == Command::CopyTransform)
                {
                    Requests.Clipboard = TransformText(*transform);
                }
                else if (const world::Shape* shape = world.Find<world::Shape>(picked);
                         shape != nullptr && command == Command::CopyMeshName)
                {
                    Requests.Clipboard =
                        MeshName(report.Models != nullptr ? report.Models->NameOf(shape->Model) : std::string_view{},
                                 shape->Model);
                }
            }

            void Reveal(PanelId panel)
            {
                Shown[static_cast<usize>(panel)] = true;
                ImGui::SetWindowFocus(TitleOf(panel));
            }

            void Reload()
            {
                const std::string title = Settings.Title;
                const f32 volume = Settings.Volume;
                Settings = LoadEditorSettings(Settings.Folder);
                Settings.Title = title;
                Settings.Volume = volume;
                ImGui::GetStyle() = ImGuiStyle();
                Style = ApplyTheme(ImGui::GetStyle(), Settings);
                Log::Instance().KeepLines(Settings.LogLines);
                Edits.Queue().Limit(Settings.UndoSteps);
                Reset();
                BFROST_LOG_INFO(Engine, "editor settings reloaded");
            }

            void Reset()
            {
                CloseHidden();
                Room = {0.0F, 0.0F};
                Docks.Rebuild();
            }

            template <typename Content>
            void Panel(PanelId panel, Content&& content, bool isBuilt = true)
            {
                Dock::Panel(Style, TitleOf(panel), Shown[static_cast<usize>(panel)], std::forward<Content>(content),
                            isBuilt);
            }

            void ShowPanels(world::World& world, const application::DebugReport& report, u32 picture)
            {
                Panel(PanelId::Hierarchy, [&] { Entities.Show(Style, world, report.FrameSeconds, Edits.Queue()); });
                Panel(PanelId::Properties,
                      [&] { Inspector.Show(Style, world, Entities.Selected(), report.Models, Edits.Queue()); });
                Panel(PanelId::Scene, [] { ImGui::TextDisabled("  The Scene view is not built yet."); }, false);
                Panel(PanelId::Game, [&] { ShowGame(world, report, picture); });
                Panel(PanelId::Content,
                      [&]
                      {
                          const std::filesystem::path opened = Browser.Show(Style, Settings.Title);
                          if (!opened.empty())
                          {
                              Viewer.Open(opened);
                          }
                      });

                Panel(PanelId::Console, [&] { Messages.Show(Style); });
                Panel(PanelId::Statistics, [&] { ShowStatistics(report); });
            }

            void ShowGame(world::World& world, const application::DebugReport& report, u32 picture)
            {
                const ImVec2 room = ImGui::GetContentRegionAvail();
                Room = {room.x, room.y - VIEWPORT_BAR * Style.Scale};
                const FrameFigures figures{.FramesPerSecond = ImGui::GetIO().Framerate,
                                           .Entities = world.Size(),
                                           .Draws = report.Graphics.Meshes + report.Graphics.Boxes};
                IsOverPicture = ShowViewport(Style, picture, figures);
                if (picture != 0)
                {
                    IsOnGizmo = Mover.Show(report, world, Entities.Selected(), Edits.Queue());
                }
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
            SceneEdits Edits;
            MoveGizmo Mover;
            Playback Running;
            ContentBrowser Browser;
            LogPanel Messages;
            TextViewer Viewer;
            SettingsWindow Preferences;
            BuildWindow Builder;
            application::EditorRequests Requests;
            Command Waiting = Command::None;
            HelpPage Help = HelpPage::None;
            DebugPanel Statistics;
            Vec2 Room{0.0F, 0.0F};
            bool IsOverPicture = false;
            bool IsOnGizmo = false;
            bool IsTextWanted = false;
            bool IsCommandHeld = false;
        };
    }  // namespace

    std::unique_ptr<Editor> MakeEditor(const EditorSettings& settings)
    {
        return std::make_unique<ImguiEditor>(settings);
    }

}  // namespace bfrost::editor
