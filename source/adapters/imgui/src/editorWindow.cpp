#include "bottomPanels.h"
#include "hierarchy.h"
#include "host.h"
#include "properties.h"
#include "theme.h"

#include <application/editorWindow.h>

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <format>
#include <system_error>

namespace bfrost::imgui
{
    namespace
    {
        constexpr const char* HIERARCHY = "Scene Hierarchy";
        constexpr const char* PROPERTIES = "Properties";
        constexpr const char* VIEWPORT = "Viewport";
        constexpr const char* CONTENT = "Content Browser";
        constexpr const char* LOG = "Log";
        constexpr const char* FONT_FILE = "fonts/Roboto-Medium.ttf";

        struct Panels
        {
        public:
            bool IsHierarchyShown = true;
            bool IsPropertiesShown = true;
            bool IsViewportShown = true;
            bool IsContentShown = true;
            bool IsLogShown = true;
        };

        class ImguiEditor final : public application::EditorWindow
        {
        public:
            ImguiEditor(const application::DebugStyle& style, const application::EditorSettings& settings)
                : Layer(style),
                  Settings(settings)
            {
                ApplyEditorTheme(ImGui::GetStyle(), style, Settings.FontSize);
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
                return IsTextWanted;
            }

            bool Draw(world::World& world, u32 picture, const application::DebugPointer& pointer, Vec2 screen,
                      f32 seconds, renderer::Renderer& renderer) override
            {
                const Extent2 size = PictureSize(screen);
                Layer.Begin(pointer, screen, seconds);
                ShowMenu(world, renderer.Stats());
                const ImGuiID dock = ImGui::GetID("dock");
                const bool isNew = !IsBuilt;
                if (isNew)
                {
                    BuildLayout(dock);
                }

                ImGui::DockSpaceOverViewport(dock, nullptr,
                                             static_cast<ImGuiDockNodeFlags>(ImGuiDockNodeFlags_NoCloseButton));
                ShowPicture(picture, size);
                ShowPanels(world, seconds);
                if (isNew)
                {
                    ImGui::SetWindowFocus(CONTENT);
                }

                IsTextWanted = ImGui::GetIO().WantTextInput;
                const bool isDragging = ImGui::IsAnyItemActive();
                return Layer.End(renderer) && (!IsOverPicture || isDragging);
            }

        private:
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

                if (ImGui::BeginMenu("View"))
                {
                    ImGui::MenuItem(HIERARCHY, nullptr, &Shown.IsHierarchyShown);
                    ImGui::MenuItem(PROPERTIES, nullptr, &Shown.IsPropertiesShown);
                    ImGui::MenuItem(VIEWPORT, nullptr, &Shown.IsViewportShown);
                    ImGui::MenuItem(CONTENT, nullptr, &Shown.IsContentShown);
                    ImGui::MenuItem(LOG, nullptr, &Shown.IsLogShown);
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

            void ShowPanels(world::World& world, f32 seconds)
            {
                ShowPanel(HIERARCHY, Shown.IsHierarchyShown, [&] { Entities.Show(world, seconds); });
                ShowPanel(PROPERTIES, Shown.IsPropertiesShown, [&] { ShowProperties(world, Entities.Selected()); });
                ShowPanel(CONTENT, Shown.IsContentShown, [&] { Content.Show(); });
                ShowPanel(LOG, Shown.IsLogShown, [&] { Messages.Show(); });
            }

        private:
            Host Layer;
            application::EditorSettings Settings;
            Panels Shown;
            Hierarchy Entities;
            ContentBrowser Content;
            LogPanel Messages;
            Vec2 Room{0.0F, 0.0F};
            bool IsBuilt = false;
            bool IsOverPicture = false;
            bool IsTextWanted = false;
        };
    }  // namespace

}  // namespace bfrost::imgui

namespace bfrost::application
{

    std::unique_ptr<EditorWindow> EditorWindow::Create(const DebugStyle& style, const EditorSettings& settings)
    {
        return std::make_unique<imgui::ImguiEditor>(style, settings);
    }

}  // namespace bfrost::application
