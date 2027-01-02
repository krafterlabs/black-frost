#include "editorWindow.h"

#include "entityEdit.h"
#include "imgui/fonts.h"
#include "imgui/host.h"
#include "imgui/icons.h"
#include "imgui/theme.h"
#include "names.h"
#include "outline.h"
#include "panels/contentBrowser.h"
#include "panels/debugPanel.h"
#include "panels/gizmo.h"
#include "panels/hierarchy.h"
#include "panels/logPanel.h"
#include "panels/properties.h"
#include "panels/sceneView.h"
#include "panels/textViewer.h"
#include "panels/viewport.h"
#include "playback.h"
#include "sceneDocument.h"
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
        std::string AssetsPath()
        {
            std::error_code unknown;
            return std::filesystem::absolute("assetsSrc", unknown).string();
        }

        class ImguiEditor final : public Editor
        {
        public:
            explicit ImguiEditor(const EditorSettings& settings)
                : Settings(settings),
                  Style(ApplyTheme(ImGui::GetStyle(), Settings)),
                  Edits(settings.UndoSteps),
                  Scene(settings.Camera),
                  Mover(settings.Steps)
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
                return IsTextWanted || IsCommandHeld || IsSceneShown;
            }

            std::optional<f32> UpdateSeconds(f32 elapsed) override
            {
                return Running.UpdateSeconds(elapsed);
            }

            void Run(Command command) override
            {
                Waiting = command;
            }

            std::optional<renderer::Camera> ViewCamera(const renderer::Camera& game) override
            {
                if (!IsSceneShown)
                {
                    return std::nullopt;
                }

                Scene.Camera().Follow(game);
                return Scene.Camera().View();
            }

            GizmoState Tools() const override
            {
                return Mover.State();
            }

            application::EditorRequests TakeRequests() override
            {
                return std::exchange(Requests, {});
            }

            bool Draw(world::World& world, const application::DebugReport& report, u32 picture,
                      const application::DebugPointer& pointer, renderer::Renderer& renderer) override
            {
                Statistics.Record(report.FrameSeconds);
                Layer.Begin(pointer, report.Screen, report.PixelDensity, report.FrameSeconds);
                ReadKeys(pointer);
                ShowBars(world);
                Docks.Show(Style);
                IsOverPicture = false;
                IsOnGizmo = false;
                const bool wasSceneDrawn = IsSceneShown;
                IsSceneShown = false;
                ShowPanels(world, report, pointer, picture, wasSceneDrawn);
                Viewer.Show(Style, Docks.Centre());
                ShowHelpWindow(Style, Help);
                ShowBuild();
                SetClipboard(Layer.TakeCopied());
                if (const Command chosen = Preferences.Show(Style); chosen != Command::None)
                {
                    Waiting = chosen;
                }

                Execute(std::exchange(Waiting, Command::None), world, report);
                Edits.Apply(world, Entities);
                Document.Follow(Running.IsStopped(), Access(world, report));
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
                const bool isKeyOurs = !IsTextWanted && !IsCommandHeld && !pointer.IsLookDown;
                if (isKeyOurs && (IsSceneShown || Running.IsPaused()))
                {
                    Mover.ReadKeys(pointer.Typed);
                }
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
                                      .HasParent = isAlive && world.Find<world::Parent>(picked) != nullptr &&
                                                   world.IsAlive(world.Find<world::Parent>(picked)->Of),
                                      .HasProject = Builder.HasProject(),
                                      .IsBuilding = Builder.IsBusy(),
                                      .IsPaused = Running.IsPaused(),
                                      .IsStopped = Running.IsStopped(),
                                      .CanUndo = Edits.Queue().CanUndo(),
                                      .CanRedo = Edits.Queue().CanRedo(),
                                      .IsSceneShown = IsSceneShown,
                                      .Tools = Mover.State()};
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
                    ShowStatusBar(Style, isAlive ? NameOf(world, picked) : std::string(), Running.IsPaused(),
                                  Running.IsStopped());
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
                case Command::SaveLayout:
                    Docks.Save(Settings, Shown);
                    break;
                case Command::ForgetLayout:
                    ForgetLayout(Settings.Folder);
                    [[fallthrough]];
                case Command::ReloadSettings:
                    Reload();
                    break;
                case Command::CopyAssetsPath:
                    Requests.Clipboard = AssetsPath();
                    break;
                case Command::Quit:
                    Requests.IsQuitting = true;
                    break;
                case Command::CopyEntityName:
                case Command::CopyTransform:
                case Command::CopyMeshName:
                    SetClipboard(CopiedText(command, world, report.Models, Entities.Selected()));
                    break;
                case Command::ResetLayout:
                    Reset();
                    break;
                case Command::ShowAllPanels:
                    Shown.fill(true);
                    break;
                case Command::ShowStatistics:
                case Command::FindEntity:
                case Command::FrameSelection:
                case Command::ToggleEditorCamera:
                    GoTo(command, world, report);
                    break;
                case Command::Undo:
                case Command::Redo:
                case Command::SelectNext:
                case Command::SelectPrevious:
                case Command::CreateEntity:
                case Command::DuplicateEntity:
                case Command::DeleteEntity:
                case Command::ToggleVisibility:
                case Command::Unparent:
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
                    Builder.OpenProject(Settings.Code);
                    break;
                case Command::BuildScreen:
                case Command::BuildAndTest:
                case Command::Package:
                case Command::RunPackaged:
                case Command::StopBuild:
                    Builder.Run(command, Settings.LogLines);
                    break;
                default:
                    Document.Run(command, Access(world, report));
                    Running.Run(command);
                    Mover.Run(command);
                    break;
                }
            }

            void GoTo(Command command, world::World& world, const application::DebugReport& report)
            {
                if (command == Command::ShowStatistics)
                {
                    Reveal(PanelId::Statistics);
                }
                else if (command == Command::FindEntity)
                {
                    Reveal(PanelId::Hierarchy);
                    Entities.Find();
                }
                else if (command == Command::FrameSelection)
                {
                    Reveal(PanelId::Scene);
                    Scene.Frame(world, report.Models, Entities.Selected());
                }
                else
                {
                    Reveal(IsSceneShown ? PanelId::Game : PanelId::Scene);
                }
            }

            SceneAccess Access(world::World& world, const application::DebugReport& report)
            {
                return {world,
                        report.Models,
                        Edits,
                        Entities,
                        Builder.ProjectFolder(),
                        Requests,
                        usize{Settings.SceneMegabytes} * 1024 * 1024};
            }

            void ShowBuild()
            {
                std::string copied;
                Builder.Show(Style, Settings.LogLines, Settings.Code, copied);
                SetClipboard(std::move(copied));
            }

            void SetClipboard(std::string text)
            {
                if (!text.empty())
                {
                    Requests.Clipboard = std::move(text);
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

                Docks.Save(Settings, Shown);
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
                Scene.Camera().Set(Settings.Camera);
                Mover.Set(Settings.Steps);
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

            void ShowPanels(world::World& world, const application::DebugReport& report,
                            const application::DebugPointer& pointer, u32 picture, bool wasSceneDrawn)
            {
                Panel(PanelId::Hierarchy, [&] { Entities.Show(Style, world, report.FrameSeconds, Edits.Queue()); });
                Panel(PanelId::Properties,
                      [&] { Inspector.Show(Style, world, Entities.Selected(), report.Models, Edits.Queue()); });
                Panel(PanelId::Scene, [&] { ShowScene(world, report, pointer, picture, wasSceneDrawn); });
                Panel(PanelId::Game,
                      [&]
                      {
                          if (IsSceneShown || wasSceneDrawn)
                          {
                              ImGui::TextDisabled("  The picture is in the Scene tab: show this tab alone to play.");
                              return;
                          }

                          ShowGame(world, report, picture);
                      });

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
                Panel(PanelId::Statistics, [&] { Statistics.Show(report, Style.Scale); });
            }

            FrameFigures Reserve(const world::World& world, const application::DebugReport& report)
            {
                const ImVec2 room = ImGui::GetContentRegionAvail();
                Room = {room.x, room.y - VIEWPORT_BAR * Style.Scale};
                return {.FramesPerSecond = ImGui::GetIO().Framerate,
                        .Entities = world.Size(),
                        .Draws = report.Graphics.Meshes + report.Graphics.Boxes};
            }

            void ShowScene(world::World& world, const application::DebugReport& report,
                           const application::DebugPointer& pointer, u32 picture, bool wasSceneDrawn)
            {
                IsSceneShown = Docks.IsSettled(Style);
                if (wasSceneDrawn && picture != 0)
                {
                    IsOnGizmo = Scene.Show(Style,
                                           {.World = world,
                                            .Report = report,
                                            .Pointer = pointer,
                                            .Entities = Entities,
                                            .Mover = Mover,
                                            .Commands = Edits.Queue(),
                                            .IsTyping = IsTextWanted},
                                           picture, Reserve(world, report));
                }
            }

            void ShowGame(world::World& world, const application::DebugReport& report, u32 picture)
            {
                IsOverPicture = ShowViewport(Style, picture, Reserve(world, report));
                if (picture != 0)
                {
                    IsOnGizmo = Mover.Show(report, world, Entities.Selected(), Edits.Queue());
                }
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
            SceneDocument Document;
            SceneView Scene;
            Gizmo Mover;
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
            bool IsSceneShown = false;
        };
    }  // namespace

    std::unique_ptr<Editor> MakeEditor(const EditorSettings& settings)
    {
        return std::make_unique<ImguiEditor>(settings);
    }

}  // namespace bfrost::editor
