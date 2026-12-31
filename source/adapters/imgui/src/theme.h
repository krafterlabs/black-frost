#pragma once

#include <application/debugWindow.h>

struct ImGuiStyle;

namespace bfrost::imgui
{

    void ApplyTheme(ImGuiStyle& style, const application::DebugStyle& look);
    void ApplyEditorTheme(ImGuiStyle& style, const application::DebugStyle& look, f32 fontSize);

    inline constexpr u32 ACCENT = 0xE9A954;

}  // namespace bfrost::imgui
