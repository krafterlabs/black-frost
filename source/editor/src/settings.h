#pragma once

#include <base/config/config.h>
#include <base/types.h>

namespace bfrost::editor
{

    enum class Theme : u8
    {
        Dark,
        Light
    };

    struct EditorSettings
    {
    public:
        f32 LeftWidth = 0.2F;
        f32 HierarchyHeight = 0.45F;
        f32 BottomHeight = 0.27F;
        f32 FontSize = 15.0F;
        u32 LogLines = 500;
        u32 UndoSteps = 256;
        f32 UiScale = 1.0F;
        Theme Colours = Theme::Dark;
    };

    EditorSettings ReadEditorSettings(const Config& settings);

}  // namespace bfrost::editor
