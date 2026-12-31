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
                  Style(ApplyTheme(ImGui::GetStyle(), Settings))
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
                return IsTextWanted;
            }

            bool Draw(world::World& world, const application::DebugReport& report, u32 picture,
                      const application::DebugPointer& pointer, renderer::Renderer& renderer) override
            {
                Statistics.Record(report.FrameSeconds);
                Layer.Begin(pointer, report.Screen, report.FrameSeconds);
                ShowBars(world);
                Docks.Show(Style);
                IsOverPicture = false;
                ShowPanels(world, report, picture);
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

            void ShowBars(world::World& world)
            {
                const bool isResetFromMenu = ShowMenuBar(Style, Settings.Title, Shown);
                const bool isResetFromToolbar = Settings.Layout.HasToolbar && ShowToolbar(Style);
                if (Settings.Layout.HasStatusBar)
                {
                    const world::EntityId picked = Entities.Selected();
                    ShowStatusBar(Style, world.IsAlive(picked) ? NameOf(world, picked) : std::string());
                }

                if (isResetFromMenu || isResetFromToolbar)
                {
                    CloseHidden();
                    Room = {0.0F, 0.0F};
                    Docks.Rebuild();
                }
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
                Panel(PanelId::Properties, [&] { ShowProperties(Style, world, Entities.Selected()); });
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
            ContentBrowser Browser;
            LogPanel Messages;
            DebugPanel Statistics;
            Vec2 Room{0.0F, 0.0F};
            bool IsOverPicture = false;
            bool IsTextWanted = false;
        };
    }  // namespace

    std::unique_ptr<Editor> MakeEditor(const EditorSettings& settings)
    {
        return std::make_unique<ImguiEditor>(settings);
    }

}  // namespace bfrost::editor
