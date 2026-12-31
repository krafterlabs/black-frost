#include "bars.h"
#include "imgui/icons.h"

#include <imgui_internal.h>

#include <algorithm>
#include <array>
#include <span>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 INSIDE = 3.0F;
        constexpr f32 BETWEEN = 2.0F;
        constexpr f32 PLAY_AT = 652.0F / 1440.0F;

        f32 GroupWidth(const Look& look, std::span<const ButtonSpec> buttons)
        {
            f32 width = (INSIDE * 2.0F - BETWEEN) * look.Scale;
            for (const ButtonSpec& button : buttons)
            {
                width += ButtonWidth(look, button) + BETWEEN * look.Scale;
            }

            return width;
        }

        bool Group(const Look& look, ImVec2 at, std::span<const ButtonSpec> buttons)
        {
            const Box box{at, {at.x + GroupWidth(look, buttons), at.y + 34.0F * look.Scale}};
            Fill(*ImGui::GetWindowDrawList(), box, look.Colours.Bar, 7.0F * look.Scale);
            bool isPressed = false;
            f32 left = at.x + INSIDE * look.Scale;
            for (const ButtonSpec& button : buttons)
            {
                ImGui::SetCursorScreenPos({left, at.y + INSIDE * look.Scale});
                isPressed = Button(look, button) || isPressed;
                left += ButtonWidth(look, button) + BETWEEN * look.Scale;
            }

            return isPressed;
        }

        bool ShowGroups(const Look& look, ImVec2 from, f32 width)
        {
            const std::array<ButtonSpec, 3> file{{{.Id = "save", .Icon = icon::SAVE, .Label = "Save"},
                                                  {.Id = "undo", .Icon = icon::UNDO},
                                                  {.Id = "redo", .Icon = icon::REDO}}};
            const std::array<ButtonSpec, 4> tools{
                {{.Id = "select", .Icon = icon::CURSOR, .Key = "Q"},
                 {.Id = "move", .Icon = icon::MOVE, .Label = "Move", .Key = "W", .Fill = look.Colours.Accent},
                 {.Id = "rotate", .Icon = icon::ROTATE, .Key = "E"},
                 {.Id = "scale", .Icon = icon::SCALE, .Key = "R"}}};
            const std::array<ButtonSpec, 2> space{{{.Id = "world", .Icon = icon::GLOBE, .Label = "World"},
                                                   {.Id = "snap", .Icon = icon::MAGNET, .Label = "Snap"}}};
            const std::array<ButtonSpec, 4> play{
                {{.Id = "play", .Icon = icon::PLAY, .Label = "Play", .Fill = look.Colours.Play},
                 {.Id = "pause", .Icon = icon::PAUSE},
                 {.Id = "step", .Icon = icon::STEP},
                 {.Id = "stop", .Icon = icon::STOP}}};
            const std::array<ButtonSpec, 2> view{
                {{.Id = "camera", .Icon = icon::CAMERA, .Label = "Editor camera"},
                 {.Id = "layout", .Icon = icon::SLIDERS, .Label = "Reset layout", .State = ButtonState::Ready}}};

            const f32 gap = 12.0F * look.Scale;
            const f32 top = Centred(look, from.y, look.Sizes.ToolbarHeight, 34.0F);
            f32 left = from.x + 8.0F * look.Scale;
            using Buttons = std::span<const ButtonSpec>;
            for (const Buttons group : {Buttons(file), Buttons(tools), Buttons(space)})
            {
                Group(look, {left, top}, group);
                left += GroupWidth(look, group) + gap;
            }

            const f32 playAt = std::max(left, from.x + width * PLAY_AT);
            Group(look, {playAt, top}, play);
            const f32 viewAt = std::max(playAt + GroupWidth(look, play) + gap,
                                        from.x + width - GroupWidth(look, view) - 8.0F * look.Scale);
            return Group(look, {viewAt, top}, view);
        }
    }  // namespace

    bool ShowToolbar(const Look& look)
    {
        bool isReset = false;
        const f32 height = look.Sizes.ToolbarHeight * look.Scale;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0F, 0.0F});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0F);
        if (ImGui::BeginViewportSideBar("##toolbar", nullptr, ImGuiDir_Up, height, ImGuiWindowFlags_NoScrollbar))
        {
            const ImVec2 from = ImGui::GetWindowPos();
            const f32 width = ImGui::GetWindowWidth();
            ImDrawList& list = *ImGui::GetWindowDrawList();
            const ImU32 top = Paint(look.Colours.BarTop);
            const ImU32 bottom = Paint(look.Colours.Header);
            list.AddRectFilledMultiColor(from, {from.x + width, from.y + height}, top, top, bottom, bottom);
            list.AddLine(from, {from.x + width, from.y}, Paint(look.Colours.Edge), look.Scale);
            isReset = ShowGroups(look, from, width);
        }

        ImGui::End();
        ImGui::PopStyleVar(2);
        return isReset;
    }

}  // namespace bfrost::editor
