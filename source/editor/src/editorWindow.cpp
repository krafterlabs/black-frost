#include "editorWindow.h"

#include "imgui/host.h"
#include "imgui/theme.h"
#include "panels/contentBrowser.h"
#include "panels/debugPanel.h"
#include "panels/hierarchy.h"
#include "panels/logPanel.h"
#include "panels/properties.h"

#include <application/commands.h>

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <format>
#include <system_error>
#include <utility>

namespace bfrost::editor
{
    namespace
    {
        constexpr const char* HIERARCHY = "Scene Hierarchy";
        constexpr const char* PROPERTIES = "Properties";
        constexpr const char* VIEWPORT = "Viewport";
        constexpr const char* CONTENT = "Content Browser";
        constexpr const char* LOG = "Log";
        constexpr const char* STATISTICS = "Statistics";
        constexpr const char* FONT_FILE = "fonts/Roboto-Medium.ttf";
        constexpr f32 STEP_SECONDS = 1.0F / 60.0F;

        struct Panels
        {
        public:
            bool IsHierarchyShown = true;
            bool IsPropertiesShown = true;
            bool IsViewportShown = true;
            bool IsContentShown = true;
            bool IsLogShown = true;
            bool IsStatisticsShown = true;
        };

        class ImguiEditor final : public Editor
        {
        public:
            explicit ImguiEditor(const EditorSettings& settings) : Settings(settings), History(settings.UndoSteps)
            {
                ApplyTheme(ImGui::GetStyle(), Settings);
                ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly = true;
                std::error_code unreadable;
                if (std::filesystem::exists(FONT_FILE, unreadable))
                {
                    ImGui::GetIO().Fonts->AddFontFromFileTTF(FONT_FILE);
                }
            }

            Extent2 PictureSize(Vec2 screen) const override
            {
                const Vec2 room = Room.x > 0.0F ? Room
                                                : Vec2{screen.x * (1.0F - Settings.LeftWidth),
                                                       screen.y * (1.0F - Settings.BottomHeight)};
                const f32 aspect = std::max(screen.x, 1.0F) / std::max(screen.y, 1.0F);
                const f32 width = std::min(room.x, room.y * aspect);
                return {static_cast<u32>(std::max(width, 1.0F)), static_cast<u32>(std::max(width / aspect, 1.0F))};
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
                const Extent2 size = PictureSize(report.Screen);
                Statistics.Record(report.FrameSeconds);
                Layer.Begin(pointer, report.Screen, report.FrameSeconds);
                ReadShortcuts(pointer);
                ShowMenu(world, report.Graphics);
                const ImGuiID dock = ImGui::GetID("dock");
                const bool isNew = !IsBuilt;
                if (isNew)
                {
                    BuildLayout(dock);
                }

                ImGui::DockSpaceOverViewport(dock, nullptr,
                                             static_cast<ImGuiDockNodeFlags>(ImGuiDockNodeFlags_NoCloseButton));
                ShowPicture(picture, size);
                ShowPanels(world, report);
                if (isNew)
                {
                    ImGui::SetWindowFocus(CONTENT);
                }

                Run(world);
                IsTextWanted = ImGui::GetIO().WantTextInput;
                const bool isDragging = ImGui::IsAnyItemActive();
                return Layer.End(renderer) && (!IsOverPicture || isDragging);
            }

        private:
            enum class Asked : u8
            {
                Nothing,
                Undo,
                Redo
            };

            void ReadShortcuts(const application::DebugPointer& pointer)
            {
                const bool isUndo = pointer.IsCommandDown && pointer.IsUndoDown;
                const bool isPause = pointer.IsCommandDown && pointer.IsPauseDown;
                if (isUndo && !WasUndo && !IsTextWanted)
                {
                    Request = pointer.IsShiftDown ? Asked::Redo : Asked::Undo;
                }

                if (isPause && !WasPause)
                {
                    IsPaused = !IsPaused;
                }

                WasUndo = isUndo;
                WasPause = isPause;
                IsCommandHeld = pointer.IsCommandDown;
            }

            void Run(world::World& world)
            {
                History.Apply(world);
                const Asked request = std::exchange(Request, Asked::Nothing);
                if (request == Asked::Undo)
                {
                    History.Undo(world);
                }
                else if (request == Asked::Redo)
                {
                    History.Redo(world);
                }
                else
                {
                    return;
                }

                Entities.Invalidate();
            }

            void ShowEditMenu()
            {
                if (!ImGui::BeginMenu("Edit"))
                {
                    return;
                }

                if (ImGui::MenuItem("Undo", "Cmd+Z", false, History.CanUndo()))
                {
                    Request = Asked::Undo;
                }

                if (ImGui::MenuItem("Redo", "Shift+Cmd+Z", false, History.CanRedo()))
                {
                    Request = Asked::Redo;
                }

                ImGui::EndMenu();
            }

            void ShowPlayMenu()
            {
                if (!ImGui::BeginMenu("Play"))
                {
                    return;
                }

                if (ImGui::MenuItem(IsPaused ? "Resume" : "Pause", "Cmd+."))
                {
                    IsPaused = !IsPaused;
                }

                if (ImGui::MenuItem("Step one frame", nullptr, false, IsPaused))
                {
                    IsStepAsked = true;
                }

                ImGui::EndMenu();
            }

            void ShowTransport()
            {
                if (ImGui::Button(IsPaused ? "Resume" : "Pause"))
                {
                    IsPaused = !IsPaused;
                }

                ImGui::BeginDisabled(!IsPaused);
                if (ImGui::Button("Step"))
                {
                    IsStepAsked = true;
                }

                ImGui::EndDisabled();
            }

            void BuildLayout(ImGuiID dock)
            {
                const ImVec2 size = ImGui::GetMainViewport()->WorkSize;
                ImGui::DockBuilderRemoveNode(dock);
                ImGui::DockBuilderAddNode(dock, ImGuiDockNodeFlags_DockSpace);
                ImGui::DockBuilderSetNodeSize(dock, size);
                ImGuiID middle = dock;
                ImGuiID left = ImGui::DockBuilderSplitNode(middle, ImGuiDir_Left, Settings.LeftWidth, nullptr, &middle);
                const ImGuiID bottom =
                    ImGui::DockBuilderSplitNode(middle, ImGuiDir_Down, Settings.BottomHeight, nullptr, &middle);
                const ImGuiID under =
                    ImGui::DockBuilderSplitNode(left, ImGuiDir_Down, 1.0F - Settings.HierarchyHeight, nullptr, &left);
                ImGui::DockBuilderDockWindow(HIERARCHY, left);
                ImGui::DockBuilderDockWindow(PROPERTIES, under);
                ImGui::DockBuilderDockWindow(VIEWPORT, middle);
                ImGui::DockBuilderDockWindow(CONTENT, bottom);
                ImGui::DockBuilderDockWindow(LOG, bottom);
                ImGui::DockBuilderDockWindow(STATISTICS, bottom);
                ImGui::DockBuilderFinish(dock);
                Room = {0.0F, 0.0F};
                IsBuilt = true;
            }

            void ShowMenu(const world::World& world, const renderer::FrameStats& stats)
            {
                if (!ImGui::BeginMainMenuBar())
                {
                    return;
                }

                ShowEditMenu();
                if (ImGui::BeginMenu("View"))
                {
                    ImGui::MenuItem(HIERARCHY, nullptr, &Shown.IsHierarchyShown);
                    ImGui::MenuItem(PROPERTIES, nullptr, &Shown.IsPropertiesShown);
                    ImGui::MenuItem(VIEWPORT, nullptr, &Shown.IsViewportShown);
                    ImGui::MenuItem(CONTENT, nullptr, &Shown.IsContentShown);
                    ImGui::MenuItem(LOG, nullptr, &Shown.IsLogShown);
                    ImGui::MenuItem(STATISTICS, nullptr, &Shown.IsStatisticsShown);
                    ImGui::EndMenu();
                }

                if (ImGui::BeginMenu("Window"))
                {
                    if (ImGui::MenuItem("Reset layout"))
                    {
                        Shown = {};
                        IsBuilt = false;
                    }

                    ImGui::EndMenu();
                }

                ShowPlayMenu();
                ImGui::Separator();
                ShowTransport();
                std::array<char, 96> text{};
                std::format_to_n(text.data(), text.size() - 1, "{:.0f} fps   {} entities   {} draws",
                                 ImGui::GetIO().Framerate, world.Size(), stats.Meshes + stats.Boxes);
                ImGui::SameLine(ImGui::GetWindowWidth() - ImGui::CalcTextSize(text.data()).x - 12.0F);
                ImGui::TextDisabled("%s", text.data());
                ImGui::EndMainMenuBar();
            }

            void ShowPicture(u32 picture, Extent2 size)
            {
                IsOverPicture = false;
                if (!Shown.IsViewportShown)
                {
                    return;
                }

                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0F, 0.0F});
                if (ImGui::Begin(VIEWPORT, &Shown.IsViewportShown))
                {
                    const ImVec2 room = ImGui::GetContentRegionAvail();
                    Room = {room.x, room.y};
                    if (picture != 0)
                    {
                        const ImVec2 shown{static_cast<f32>(size.Width), static_cast<f32>(size.Height)};
                        const ImVec2 at = ImGui::GetCursorPos();
                        ImGui::SetCursorPos({at.x + std::max(room.x - shown.x, 0.0F) * 0.5F,
                                             at.y + std::max(room.y - shown.y, 0.0F) * 0.5F});
                        ImGui::Image(static_cast<ImTextureID>(picture), shown);
                        IsOverPicture = ImGui::IsItemHovered();
                    }
                }

                ImGui::End();
                ImGui::PopStyleVar();
            }

            template <typename Content>
            static void ShowPanel(const char* title, bool& isShown, Content&& content)
            {
                if (!isShown)
                {
                    return;
                }

                if (ImGui::Begin(title, &isShown))
                {
                    content();
                }

                ImGui::End();
            }

            void ShowPanels(world::World& world, const application::DebugReport& report)
            {
                ShowPanel(HIERARCHY, Shown.IsHierarchyShown, [&] { Entities.Show(world, report.FrameSeconds); });
                ShowPanel(PROPERTIES, Shown.IsPropertiesShown,
                          [&] { Inspector.Show(world, Entities.Selected(), History, !IsPaused); });
                ShowPanel(CONTENT, Shown.IsContentShown, [&] { Content.Show(); });
                ShowPanel(LOG, Shown.IsLogShown, [&] { Messages.Show(); });
                ShowPanel(STATISTICS, Shown.IsStatisticsShown, [&] { Statistics.Show(report); });
            }

        private:
            Host Layer;
            EditorSettings Settings;
            Panels Shown;
            Hierarchy Entities;
            Properties Inspector;
            application::Commands History;
            Asked Request = Asked::Nothing;
            ContentBrowser Content;
            LogPanel Messages;
            DebugPanel Statistics;
            Vec2 Room{0.0F, 0.0F};
            bool IsBuilt = false;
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
