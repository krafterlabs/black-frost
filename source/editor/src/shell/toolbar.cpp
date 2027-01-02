#include "bars.h"
#include "imgui/icons.h"

#include <imgui_internal.h>

#include <algorithm>
#include <array>
#include <span>
#include <string_view>
#include <utility>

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

        ButtonState When(bool isAble)
        {
            return isAble ? ButtonState::Ready : ButtonState::Off;
        }

        std::string_view Group(const Look& look, ImVec2 at, std::span<const ButtonSpec> buttons)
        {
            const Box box{at, {at.x + GroupWidth(look, buttons), at.y + 34.0F * look.Scale}};
            Fill(*ImGui::GetWindowDrawList(), box, look.Colours.Bar, 7.0F * look.Scale);
            std::string_view pressed;
            f32 left = at.x + INSIDE * look.Scale;
            for (const ButtonSpec& button : buttons)
            {
                ImGui::SetCursorScreenPos({left, at.y + INSIDE * look.Scale});
                if (Button(look, button))
                {
                    pressed = button.Id;
                }

                left += ButtonWidth(look, button) + BETWEEN * look.Scale;
            }

            return pressed;
        }

        Command CommandOf(std::string_view id)
        {
            constexpr std::array<std::pair<std::string_view, Command>, 15> commands{
                {{"select", Command::ToolSelect},
                 {"move", Command::ToolMove},
                 {"rotate", Command::ToolRotate},
                 {"scale", Command::ToolScale},
                 {"world", Command::ToggleSpace},
                 {"snap", Command::ToggleSnap},
                 {"camera", Command::ToggleEditorCamera},
                 {"undo", Command::Undo},
                 {"redo", Command::Redo},
                 {"play", Command::Play},
                 {"pause", Command::Pause},
                 {"step", Command::Step},
                 {"stop", Command::Stop},
                 {"save", Command::SaveScene},
                 {"layout", Command::ResetLayout}}};
            const auto found = std::ranges::find(commands, id, &std::pair<std::string_view, Command>::first);
            return found == commands.end() ? Command::None : found->second;
        }

        Command ShowGroups(const Look& look, ImVec2 from, f32 width, const MenuState& state)
        {
            const std::array<ButtonSpec, 3> file{
                {{.Id = "save", .Icon = icon::SAVE, .Label = "Save", .State = When(state.HasProject)},
                 {.Id = "undo", .Icon = icon::UNDO, .State = When(state.CanUndo)},
                 {.Id = "redo", .Icon = icon::REDO, .State = When(state.CanRedo)}}};
            const GizmoState& held = state.Tools;
            const auto tool = [&](Tool kind, const char* id, const char* glyph, const char* name, const char* key)
            {
                const bool isHeld = held.Active == kind;
                return ButtonSpec{.Id = id,
                                  .Icon = glyph,
                                  .Label = isHeld ? name : "",
                                  .Key = isHeld ? "" : key,
                                  .State = isHeld ? ButtonState::Chosen : ButtonState::Ready,
                                  .Fill = isHeld ? look.Colours.Accent : 0};
            };

            const std::array<ButtonSpec, 4> tools{{tool(Tool::Select, "select", icon::CURSOR, "Select", "Q"),
                                                   tool(Tool::Move, "move", icon::MOVE, "Move", "W"),
                                                   tool(Tool::Rotate, "rotate", icon::ROTATE, "Rotate", "E"),
                                                   tool(Tool::Scale, "scale", icon::SCALE, "Scale", "R")}};
            const std::array<ButtonSpec, 2> space{{{.Id = "world",
                                                    .Icon = icon::GLOBE,
                                                    .Label = held.IsLocal ? "Local" : "World",
                                                    .State = ButtonState::Ready},
                                                   {.Id = "snap",
                                                    .Icon = icon::MAGNET,
                                                    .Label = "Snap",
                                                    .State = held.IsSnapping ? ButtonState::Chosen : ButtonState::Ready,
                                                    .Fill = held.IsSnapping ? look.Colours.Accent : 0}}};
            const std::array<ButtonSpec, 4> play{{{.Id = "play",
                                                   .Icon = icon::PLAY,
                                                   .Label = "Play",
                                                   .State = When(state.IsPaused),
                                                   .Fill = look.Colours.Play},
                                                  {.Id = "pause", .Icon = icon::PAUSE, .State = When(!state.IsPaused)},
                                                  {.Id = "step", .Icon = icon::STEP, .State = When(state.IsPaused)},
                                                  {.Id = "stop", .Icon = icon::STOP, .State = When(!state.IsStopped)}}};
            const std::array<ButtonSpec, 2> view{
                {{.Id = "camera",
                  .Icon = icon::CAMERA,
                  .Label = "Editor camera",
                  .State = state.IsSceneShown ? ButtonState::Chosen : ButtonState::Ready,
                  .Fill = state.IsSceneShown ? look.Colours.Accent : 0},
                 {.Id = "layout", .Icon = icon::SLIDERS, .Label = "Reset layout", .State = ButtonState::Ready}}};

            const f32 gap = 12.0F * look.Scale;
            const f32 top = Centred(look, from.y, look.Sizes.ToolbarHeight, 34.0F);
            f32 left = from.x + 8.0F * look.Scale;
            using Buttons = std::span<const ButtonSpec>;
            std::string_view pressed;
            const auto show = [&](ImVec2 at, Buttons buttons)
            {
                if (const std::string_view id = Group(look, at, buttons); !id.empty())
                {
                    pressed = id;
                }
            };

            for (const Buttons group : {Buttons(file), Buttons(tools), Buttons(space)})
            {
                show({left, top}, group);
                left += GroupWidth(look, group) + gap;
            }

            const f32 playAt = std::max(left, from.x + width * PLAY_AT);
            show({playAt, top}, play);
            const f32 viewAt = std::max(playAt + GroupWidth(look, play) + gap,
                                        from.x + width - GroupWidth(look, view) - 8.0F * look.Scale);
            show({viewAt, top}, view);
            return CommandOf(pressed);
        }
    }  // namespace

    Command ShowToolbar(const Look& look, const MenuState& state)
    {
        Command chosen = Command::None;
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
            chosen = ShowGroups(look, from, width, state);
        }

        ImGui::End();
        ImGui::PopStyleVar(2);
        return chosen;
    }

}  // namespace bfrost::editor
