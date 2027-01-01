#pragma once

#include "theme.h"

#include <imgui.h>

#include <span>

namespace bfrost::editor
{

    enum class ButtonState : u8
    {
        Ready,
        Chosen,
        Off,
        NotBuilt
    };

    struct ButtonSpec
    {
    public:
        const char* Id = "";
        const char* Icon = "";
        const char* Label = "";
        const char* Key = "";
        ButtonState State = ButtonState::NotBuilt;
        u32 Fill = 0;
        f32 Height = 28.0F;
    };

    struct Box
    {
    public:
        ImVec2 From;
        ImVec2 To;
    };

    ImU32 Paint(u32 hex, f32 alpha = 1.0F);
    f32 Centred(const Look& look, f32 top, f32 height, f32 size);
    f32 TextWidth(const Look& look, const char* text, f32 size = 0.0F);
    void Write(const Look& look, ImDrawList& list, ImVec2 at, u32 colour, const char* text, f32 size = 0.0F);
    void Fill(ImDrawList& list, const Box& box, u32 colour, f32 rounding = 0.0F);
    void Edge(ImDrawList& list, const Box& box, u32 colour, f32 rounding = 0.0F);
    void RoundCorners(ImDrawList& list, const Box& box, f32 radius, u32 colour);
    void Shadow(const Look& look, ImDrawList& list, const Box& box, f32 rounding);
    f32 Keycap(const Look& look, ImDrawList& list, ImVec2 at, const char* text, bool isOff = false);
    f32 KeycapWidth(const Look& look, const char* text);
    void Tooltip(const char* text);
    void NotBuiltTip();
    f32 ButtonWidth(const Look& look, const ButtonSpec& spec);
    bool Button(const Look& look, const ButtonSpec& spec);
    void SearchField(const Look& look, const char* hint, std::span<char> text, f32 width, f32 height);

}  // namespace bfrost::editor
