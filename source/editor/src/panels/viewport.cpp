#include "viewport.h"

#include "imgui/icons.h"

#include <algorithm>
#include <array>
#include <format>
#include <span>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 HEIGHT = 28.0F;
        constexpr f32 MARGIN = 8.0F;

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

        void Strip(const Look& look, ImVec2 at, std::span<const Part> parts, bool isOff = false)
        {
            ImDrawList& list = *ImGui::GetWindowDrawList();
            f32 left = at.x + 10.0F * look.Scale;
            for (const Part& part : parts)
            {
                left += &part == parts.data() ? 0.0F : part.Gap * look.Scale;
                if (part.IsKey)
                {
                    Keycap(look, list, {left, at.y + 6.0F * look.Scale}, part.Text, isOff);
                }
                else
                {
                    Write(look, list, {left, at.y + 8.0F * look.Scale}, part.Colour, part.Text, look.Small);
                }

                left += PartWidth(look, part);
            }
        }

        void NotBuiltStrip(const Look& look, ImVec2 at, std::span<const Part> parts)
        {
            Strip(look, at, parts, true);
            const ImVec2 to{at.x + StripWidth(look, parts), at.y + HEIGHT * look.Scale};
            if (ImGui::IsMouseHoveringRect(at, to))
            {
                ImGui::SetTooltip("not built yet");
            }
        }

        f32 ShowTools(const Look& look, ImVec2 at)
        {
            const u32 off = look.Colours.Off;
            const std::array<Part, 7> parts{{{.Text = "Lit", .Colour = off},
                                             {.Text = "Wireframe", .Colour = off},
                                             {.Text = "|", .Colour = look.Colours.Edge},
                                             {.Text = icon::GRID, .Colour = off},
                                             {.Text = icon::CAMERA, .Colour = off},
                                             {.Text = "|", .Colour = look.Colours.Edge},
                                             {.Text = "Speed", .Colour = off}}};
            NotBuiltStrip(look, at, parts);
            return StripWidth(look, parts);
        }

        f32 ShowSceneTools(const Look& look, ImVec2 at, SceneBar& scene)
        {
            const u32 off = look.Colours.Off;
            const std::array<Part, 4> unbuilt{{{.Text = "Lit", .Colour = off},
                                               {.Text = "Wireframe", .Colour = off},
                                               {.Text = "|", .Colour = look.Colours.Edge},
                                               {.Text = icon::GRID, .Colour = off}}};
            NotBuiltStrip(look, at, unbuilt);
            f32 width = StripWidth(look, unbuilt);
            const std::array<Part, 1> camera{{{.Text = icon::CAMERA, .Colour = look.Colours.Text}}};
            const f32 button = StripWidth(look, camera);
            ImGui::SetCursorScreenPos({at.x + width, at.y});
            scene.IsResetAsked = ImGui::InvisibleButton("##gameCamera", {button, HEIGHT * look.Scale});
            Tooltip("Move to the game camera");
            Strip(look, {at.x + width, at.y}, camera);
            width += button;
            std::array<char, 24> speed{};
            std::format_to_n(speed.data(), speed.size() - 1, "Speed {:.1f}", scene.Speed);
            const std::array<Part, 2> shown{
                {{.Text = "|", .Colour = look.Colours.Edge}, {.Text = speed.data(), .Colour = look.Colours.Soft}}};
            Strip(look, {at.x + width, at.y}, shown);
            return width + StripWidth(look, shown);
        }

        void ShowHints(const Look& look, ImVec2 at, f32 room)
        {
            const u32 off = look.Colours.Soft;
            const std::array<Part, 6> parts{{{.Text = "Right drag", .IsKey = true},
                                             {.Text = "look", .Colour = off},
                                             {.Text = "WASD", .IsKey = true, .Gap = 12.0F},
                                             {.Text = "fly", .Colour = off},
                                             {.Text = "F", .IsKey = true, .Gap = 12.0F},
                                             {.Text = "frame selection", .Colour = off}}};
            if (StripWidth(look, parts) <= room)
            {
                Strip(look, at, parts);
            }
        }

        f32 ShowFigures(const Look& look, ImVec2 corner, const FrameFigures& figures)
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
            const f32 width = StripWidth(look, parts);
            Strip(look, {corner.x - width, corner.y}, parts);
            return width;
        }
    }  // namespace

    bool ShowViewport(const Look& look, u32 picture, const FrameFigures& figures, SceneBar* scene)
    {
        const ImVec2 from = ImGui::GetCursorScreenPos();
        const ImVec2 room = ImGui::GetContentRegionAvail();
        if (picture == 0)
        {
            return false;
        }

        const f32 bar = VIEWPORT_BAR * look.Scale;
        const f32 margin = MARGIN * look.Scale;
        const f32 top = from.y + (bar - HEIGHT * look.Scale) * 0.5F;
        Fill(*ImGui::GetWindowDrawList(), {from, {from.x + room.x, from.y + bar}}, look.Colours.TabStrip);
        const f32 tools = scene != nullptr ? ShowSceneTools(look, {from.x + margin, top}, *scene)
                                           : ShowTools(look, {from.x + margin, top});
        const f32 numbers = ShowFigures(look, {from.x + room.x - margin, top}, figures);
        if (scene != nullptr)
        {
            ShowHints(look, {from.x + margin + tools, top}, room.x - margin * 2.0F - tools - numbers);
        }

        ImGui::SetCursorScreenPos({from.x, from.y + bar});
        ImGui::Image(static_cast<ImTextureID>(picture), {room.x, std::max(room.y - bar, 1.0F)});
        return ImGui::IsItemHovered();
    }

}  // namespace bfrost::editor
