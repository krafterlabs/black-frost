#pragma once

#include "imgui/widgets.h"

namespace bfrost::editor
{

    struct FrameFigures
    {
    public:
        f32 FramesPerSecond = 0.0F;
        u32 Entities = 0;
        u32 Draws = 0;
    };

    inline constexpr f32 VIEWPORT_BAR = 30.0F;

    bool ShowViewport(const Look& look, u32 picture, const FrameFigures& figures);

}  // namespace bfrost::editor
