#pragma once

#include "settings.h"

struct ImGuiStyle;

namespace bfrost::editor
{

    struct Palette
    {
    public:
        u32 Gap;
        u32 Bar;
        u32 BarTop;
        u32 TabStrip;
        u32 Field;
        u32 Panel;
        u32 Header;
        u32 Hover;
        u32 Line;
        u32 Edge;
        u32 Text;
        u32 Soft;
        u32 Dim;
        u32 Off;
        u32 Accent;
        u32 OnAccent;
        u32 Play;
        u32 Water;
        u32 Model;
        u32 Gate;
        u32 Folder;
        u32 Info;
        u32 Warning;
        u32 Error;
        u32 Running;
    };

    struct Look
    {
    public:
        Palette Colours{};
        f32 Scale = 1.0F;
        f32 Text = 13.0F;
        f32 Small = 12.0F;
        f32 Tag = 11.0F;
        LayoutSettings Sizes{};
    };

    Look ApplyTheme(ImGuiStyle& style, const EditorSettings& settings);

}  // namespace bfrost::editor
