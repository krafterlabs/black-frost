#include "viewport.h"

#include "imgui/icons.h"

#include <array>
#include <format>
#include <span>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 HEIGHT = 28.0F;
        constexpr f32 MARGIN = 10.0F;

        struct Part
        {
        public:
            const char* Text = "";
            bool IsKey = false;
            u32 Colour = 0;
            f32 Gap = 8.0F;
        };

        f32 PartWidth(const Look& look, const Part& part)
        {
            return part.IsKey ? KeycapWidth(look, part.Text) : TextWidth(look, part.Text, look.Small);
        }

        f32 StripWidth(const Look& look, std::span<const Part> parts)
        {
            f32 width = 20.0F * look.Scale;
            for (const Part& part : parts)
            {
                width += PartWidth(look, part) + (&part == parts.data() ? 0.0F : part.Gap * look.Scale);
            }

            return width;
        }

        bool Strip(const Look& look, ImVec2 at, std::span<const Part> parts)
        {
            const Box box{at, {at.x + StripWidth(look, parts), at.y + HEIGHT * look.Scale}};
            ImDrawList& list = *ImGui::GetWindowDrawList();
            Shadow(look, list, box, 6.0F * look.Scale);
            list.AddRectFilled(box.From, box.To, Paint(look.Colours.TabStrip, 0.92F), 6.0F * look.Scale);
            list.AddRect(box.From, box.To, Paint(look.Colours.Text, 0.08F), 6.0F * look.Scale);
            f32 left = at.x + 10.0F * look.Scale;
            for (const Part& part : parts)
            {
                left += &part == parts.data() ? 0.0F : part.Gap * look.Scale;
                if (part.IsKey)
                {
                    Keycap(look, list, {left, at.y + 6.0F * look.Scale}, part.Text);
                }
                else
                {
                    Write(look, list, {left, at.y + 8.0F * look.Scale}, part.Colour, part.Text, look.Small);
                }

                left += PartWidth(look, part);
            }

            return ImGui::IsMouseHoveringRect(box.From, box.To);
        }

        bool ShowTools(const Look& look, ImVec2 at)
        {
            const u32 off = look.Colours.Off;
            const std::array<Part, 7> parts{{{.Text = "Lit", .Colour = off},
                                             {.Text = "Wireframe", .Colour = off},
                                             {.Text = "|", .Colour = look.Colours.Edge},
                                             {.Text = icon::GRID, .Colour = off},
                                             {.Text = icon::CAMERA, .Colour = off},
                                             {.Text = "|", .Colour = look.Colours.Edge},
                                             {.Text = "Speed", .Colour = off}}};
            const bool isOver = Strip(look, at, parts);
            if (isOver)
            {
                ImGui::SetTooltip("not built yet");
            }

            return isOver;
        }

        bool ShowHints(const Look& look, ImVec2 at)
        {
            const u32 off = look.Colours.Off;
            const std::array<Part, 6> parts{{{.Text = "Right drag", .IsKey = true},
                                             {.Text = "look", .Colour = off},
                                             {.Text = "WASD", .IsKey = true, .Gap = 12.0F},
                                             {.Text = "fly", .Colour = off},
                                             {.Text = "F", .IsKey = true, .Gap = 12.0F},
                                             {.Text = "frame selection", .Colour = off}}};
            const bool isOver = Strip(look, at, parts);
            if (isOver)
            {
                ImGui::SetTooltip("not built yet");
            }

            return isOver;
        }

        bool ShowFigures(const Look& look, ImVec2 corner, const FrameFigures& figures)
        {
            std::array<std::array<char, 16>, 3> numbers{};
            std::format_to_n(numbers[0].data(), 15, "{:.0f}", figures.FramesPerSecond);
            std::format_to_n(numbers[1].data(), 15, "{}", figures.Entities);
            std::format_to_n(numbers[2].data(), 15, "{}", figures.Draws);
            const u32 text = look.Colours.Text;
            const u32 soft = look.Colours.Soft;
            const std::array<Part, 8> parts{{{.Text = numbers[0].data(), .Colour = text},
                                             {.Text = "fps", .Colour = soft, .Gap = 5.0F},
                                             {.Text = "|", .Colour = look.Colours.Edge},
                                             {.Text = numbers[1].data(), .Colour = text},
                                             {.Text = "entities", .Colour = soft, .Gap = 5.0F},
                                             {.Text = "|", .Colour = look.Colours.Edge},
                                             {.Text = numbers[2].data(), .Colour = text},
                                             {.Text = "draws", .Colour = soft, .Gap = 5.0F}}};
            return Strip(look, {corner.x - StripWidth(look, parts), corner.y}, parts);
        }
    }  // namespace

    bool ShowViewport(const Look& look, u32 picture, const FrameFigures& figures)
    {
        const ImVec2 from = ImGui::GetCursorScreenPos();
        const ImVec2 room = ImGui::GetContentRegionAvail();
        if (picture == 0)
        {
            return false;
        }

        ImGui::Image(static_cast<ImTextureID>(picture), room);
        const bool isOverPicture = ImGui::IsItemHovered();
        const f32 margin = MARGIN * look.Scale;
        const f32 bottom = from.y + room.y - margin - HEIGHT * look.Scale;
        const bool isOverTools = ShowTools(look, {from.x + margin, from.y + margin});
        const bool isOverHints = ShowHints(look, {from.x + margin, bottom});
        const bool isOverFigures = ShowFigures(look, {from.x + room.x - margin, bottom}, figures);
        return isOverPicture && !isOverTools && !isOverHints && !isOverFigures;
    }

}  // namespace bfrost::editor
