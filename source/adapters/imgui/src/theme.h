#pragma once

#include <application/debugWindow.h>

struct ImGuiStyle;

namespace bfrost::imgui
{

    void ApplyTheme(ImGuiStyle& style, const application::DebugStyle& look);

}  // namespace bfrost::imgui
