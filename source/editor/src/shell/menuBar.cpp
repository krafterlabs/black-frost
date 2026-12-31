#include "bars.h"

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

        void ViewItems(PanelSwitches& shown)
        {
            constexpr std::array<const char*, PANEL_COUNT> names{"Hierarchy",       "Properties", "Scene",     "Game",
                                                                 "Content Browser", "Console",    "Statistics"};
            for (usize panel = 0; panel < PANEL_COUNT; ++panel)
            {
                ImGui::MenuItem(names[panel], nullptr, &shown[panel]);
            }
        }

        bool ShowMenus(const Look& look, PanelSwitches& shown)
        {
            bool isReset = false;
            Menu(look, "File", [] { NotBuiltItems({"Open scene", "Save scene"}); });
            Menu(look, "Edit", [] { NotBuiltItems({"Undo", "Redo"}); });
            Menu(look, "View", [&] { ViewItems(shown); });
            Menu(look, "Entity", [] { NotBuiltItems({"Create", "Duplicate", "Delete"}); });
            Menu(look, "Run", [] { NotBuiltItems({"Play", "Pause", "Step", "Stop"}); });
            Menu(look, "Window", [&] { isReset = ImGui::MenuItem("Reset layout"); });
            Menu(look, "Help", [] { NotBuiltItems({"Guide", "About Blackfrost"}); });
            return isReset;
        }
    }  // namespace

    bool ShowMenuBar(const Look& look, const std::string& title, PanelSwitches& shown)
    {
        bool isReset = false;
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
            isReset = ShowMenus(look, shown);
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
        return isReset;
    }

}  // namespace bfrost::editor
