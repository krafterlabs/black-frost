#include "widgets.h"

#include "icons.h"

#include <algorithm>
#include <string_view>

namespace bfrost::editor
{
    namespace
    {
        constexpr int SHADOW_STEPS = 8;
        constexpr f32 ICON_WIDTH = 16.0F;
        constexpr f32 GAP = 6.0F;
        constexpr std::string_view COMMAND = "\u2318";
        constexpr f32 COMMAND_WIDTH = 13.0F;

        void CommandSign(const Look& look, ImDrawList& list, ImVec2 centre, u32 colour)
        {
            const f32 half = 2.0F * look.Scale;
            const f32 loop = 2.0F * look.Scale;
            const f32 reach = half + loop;
            for (const f32 side : {-half, half})
            {
                list.AddLine({centre.x + side, centre.y - reach}, {centre.x + side, centre.y + reach}, Paint(colour));
                list.AddLine({centre.x - reach, centre.y + side}, {centre.x + reach, centre.y + side}, Paint(colour));
            }

            for (const f32 across : {-1.0F, 1.0F})
            {
                for (const f32 down : {-1.0F, 1.0F})
                {
                    list.AddCircle({centre.x + across * (half + loop), centre.y + down * (half + loop)}, loop,
                                   Paint(colour), 12);
                }
            }
        }

        f32 PartsWidth(const Look& look, const ButtonSpec& spec)
        {
            f32 width = 0.0F;
            const auto add = [&](f32 part)
            {
                width += part + (width > 0.0F ? GAP * look.Scale : 0.0F);
            };

            if (*spec.Icon != '\0')
            {
                add(ICON_WIDTH * look.Scale);
            }

            if (*spec.Label != '\0')
            {
                add(TextWidth(look, spec.Label));
            }

            if (*spec.Key != '\0')
            {
                add(KeycapWidth(look, spec.Key));
            }

            return width;
        }

        void DrawParts(const Look& look, const ButtonSpec& spec, ImVec2 at, u32 colour)
        {
            ImDrawList& list = *ImGui::GetWindowDrawList();
            const f32 middle = at.y + spec.Height * look.Scale * 0.5F;
            const f32 top = middle - look.Text * look.Scale * 0.5F;
            if (*spec.Icon != '\0')
            {
                const f32 width = TextWidth(look, spec.Icon);
                Write(look, list, {at.x + (ICON_WIDTH * look.Scale - width) * 0.5F, top}, colour, spec.Icon);
                at.x += (ICON_WIDTH + GAP) * look.Scale;
            }

            if (*spec.Label != '\0')
            {
                Write(look, list, {at.x, top}, colour, spec.Label);
                at.x += TextWidth(look, spec.Label) + GAP * look.Scale;
            }

            if (*spec.Key != '\0')
            {
                Keycap(look, list, {at.x, middle - 8.0F * look.Scale}, spec.Key);
            }
        }
    }  // namespace

    ImU32 Paint(u32 hex, f32 alpha)
    {
        return IM_COL32((hex >> 16U) & 0xFFU, (hex >> 8U) & 0xFFU, hex & 0xFFU, static_cast<u32>(alpha * 255.0F));
    }

    f32 Centred(const Look& look, f32 top, f32 height, f32 size)
    {
        return top + (height - size) * 0.5F * look.Scale;
    }

    f32 TextWidth(const Look& look, const char* text, f32 size)
    {
        size = size > 0.0F ? size : look.Text;
        return ImGui::GetFont()->CalcTextSizeA(size * look.Scale, 10'000.0F, 0.0F, text).x;
    }

    void Write(const Look& look, ImDrawList& list, ImVec2 at, u32 colour, const char* text, f32 size)
    {
        size = size > 0.0F ? size : look.Text;
        list.AddText(ImGui::GetFont(), size * look.Scale, at, Paint(colour), text);
    }

    void Fill(ImDrawList& list, const Box& box, u32 colour, f32 rounding)
    {
        list.AddRectFilled(box.From, box.To, Paint(colour), rounding);
    }

    void Edge(ImDrawList& list, const Box& box, u32 colour, f32 rounding)
    {
        list.AddRect(box.From, box.To, Paint(colour), rounding);
    }

    void RoundCorners(ImDrawList& list, const Box& box, f32 radius, u32 colour)
    {
        const auto mask = [&](ImVec2 corner, f32 across, f32 down, int first, int last)
        {
            const ImVec2 centre{corner.x + across * radius, corner.y + down * radius};
            list.PathLineTo(corner);
            list.PathArcToFast(centre, radius, first, last);
            list.PathFillConcave(Paint(colour));
        };

        mask(box.From, 1.0F, 1.0F, 6, 9);
        mask({box.To.x, box.From.y}, -1.0F, 1.0F, 9, 12);
        mask(box.To, -1.0F, -1.0F, 0, 3);
        mask({box.From.x, box.To.y}, 1.0F, -1.0F, 3, 6);
    }

    void Shadow(const Look& look, ImDrawList& list, const Box& box, f32 rounding)
    {
        for (int step = 1; look.Sizes.HasShadows && step <= SHADOW_STEPS; ++step)
        {
            const f32 spread = static_cast<f32>(step) * look.Scale;
            const f32 alpha = 0.22F * (1.0F - static_cast<f32>(step - 1) / SHADOW_STEPS);
            const f32 drop = 3.0F * look.Scale;
            list.AddRect({box.From.x - spread, box.From.y - spread + drop},
                         {box.To.x + spread, box.To.y + spread + drop},
                         IM_COL32(0, 0, 0, static_cast<u32>(alpha * 255)), rounding + spread, look.Scale * 1.5F);
        }
    }

    f32 KeycapWidth(const Look& look, const char* text)
    {
        const bool hasSign = std::string_view(text).starts_with(COMMAND);
        const f32 words = TextWidth(look, hasSign ? text + COMMAND.size() : text, look.Tag);
        const f32 sign = hasSign ? COMMAND_WIDTH * look.Scale : 0.0F;
        return std::max(sign + words + 8.0F * look.Scale, 18.0F * look.Scale);
    }

    f32 Keycap(const Look& look, ImDrawList& list, ImVec2 at, const char* text, bool isOff)
    {
        const u32 colour = isOff ? look.Colours.Off : look.Colours.Dim;
        const f32 width = KeycapWidth(look, text);
        const Box box{at, {at.x + width, at.y + 16.0F * look.Scale}};
        Fill(list, box, look.Colours.Bar, 3.0F * look.Scale);
        Edge(list, box, look.Colours.Edge, 3.0F * look.Scale);
        list.AddLine({box.From.x + 2.0F, box.To.y}, {box.To.x - 2.0F, box.To.y}, Paint(look.Colours.Edge), look.Scale);
        const bool hasSign = std::string_view(text).starts_with(COMMAND);
        const char* words = hasSign ? text + COMMAND.size() : text;
        const f32 sign = hasSign ? COMMAND_WIDTH * look.Scale : 0.0F;
        f32 left = at.x + (width - sign - TextWidth(look, words, look.Tag)) * 0.5F;
        if (hasSign)
        {
            CommandSign(look, list, {left + 5.5F * look.Scale, at.y + 8.0F * look.Scale}, colour);
            left += sign;
        }

        Write(look, list, {left, Centred(look, at.y, 16.0F, look.Tag)}, colour, words, look.Tag);
        return width;
    }

    void Tooltip(const char* text)
    {
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        {
            ImGui::SetTooltip("%s", text);
        }
    }

    void NotBuiltTip()
    {
        Tooltip("not built yet");
    }

    f32 ButtonWidth(const Look& look, const ButtonSpec& spec)
    {
        const bool isWide = *spec.Label != '\0' || *spec.Key != '\0';
        return std::max(PartsWidth(look, spec) + (isWide ? 16.0F : 8.0F) * look.Scale, 30.0F * look.Scale);
    }

    bool Button(const Look& look, const ButtonSpec& spec)
    {
        const ImVec2 size{ButtonWidth(look, spec), spec.Height * look.Scale};
        const ImVec2 from = ImGui::GetCursorScreenPos();
        const Box box{from, {from.x + size.x, from.y + size.y}};
        const bool isNotBuilt = spec.State == ButtonState::NotBuilt;
        const bool isOff = isNotBuilt || spec.State == ButtonState::Off;
        const bool isPressed = ImGui::InvisibleButton(spec.Id, size) && !isOff;
        ImDrawList& list = *ImGui::GetWindowDrawList();
        if (spec.Fill != 0)
        {
            list.AddRectFilled(box.From, box.To, Paint(spec.Fill, isOff ? 0.45F : 1.0F), 5.0F * look.Scale);
        }
        else if (!isOff && ImGui::IsItemHovered())
        {
            Fill(list, box, look.Colours.Hover, 5.0F * look.Scale);
        }

        u32 colour = isOff ? look.Colours.Off : look.Colours.Soft;
        if (spec.Fill != 0)
        {
            colour = spec.State == ButtonState::Chosen || !isOff ? look.Colours.OnAccent : look.Colours.Soft;
        }

        DrawParts(look, spec, {from.x + (size.x - PartsWidth(look, spec)) * 0.5F, from.y}, colour);
        if (isNotBuilt)
        {
            NotBuiltTip();
        }

        return isPressed;
    }

    void SearchField(const Look& look, const char* hint, std::span<char> text, f32 width, f32 height)
    {
        const ImVec2 from = ImGui::GetCursorScreenPos();
        const Box box{from, {from.x + width, from.y + height}};
        ImDrawList& list = *ImGui::GetWindowDrawList();
        Fill(list, box, look.Colours.Field, 5.0F * look.Scale);
        Edge(list, box, look.Colours.Edge, 5.0F * look.Scale);
        const f32 line = ImGui::GetFontSize();
        Write(look, list, {from.x + 8.0F * look.Scale, from.y + (height - look.Small * look.Scale) * 0.5F},
              look.Colours.Dim, icon::SEARCH, look.Small);
        ImGui::SetCursorScreenPos({from.x + 24.0F * look.Scale, from.y});
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4{});
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4{});
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4{});
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {4.0F * look.Scale, (height - line) * 0.5F});
        ImGui::PushID(hint);
        ImGui::SetNextItemWidth(width - 28.0F * look.Scale);
        ImGui::InputTextWithHint("##search", hint, text.data(), text.size());
        ImGui::PopID();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
        ImGui::SetCursorScreenPos(from);
        ImGui::Dummy({width, height});
    }

}  // namespace bfrost::editor
