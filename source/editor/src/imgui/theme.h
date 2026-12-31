#pragma once

#include "settings.h"

struct ImGuiStyle;

namespace bfrost::editor
{

    void ApplyTheme(ImGuiStyle& style, const EditorSettings& settings);

    inline constexpr u32 ACCENT = 0xE9A954;

}  // namespace bfrost::editor
