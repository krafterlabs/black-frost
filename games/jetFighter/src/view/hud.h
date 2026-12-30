#pragma once

#include "flight/flight.h"

#include <engine.h>

namespace rimerun
{

    struct HudState
    {
    public:
        bfrost::f32 Seconds = 0.0F;  // TODO: Add elapsed time
        bool IsPaused = false;
    };

    void DrawHud(bfrost::application::Hud& hud, const Flight& jet, const HudState& state);

}  // namespace rimerun
