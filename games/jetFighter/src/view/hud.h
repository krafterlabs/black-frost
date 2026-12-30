#pragma once

#include "flight/flight.h"
#include "race/race.h"

#include <engine.h>

namespace rimerun
{

    struct HudState
    {
    public:
        bfrost::f32 Seconds = 0.0F;
        bool IsPaused = false;
        const Race* Run = nullptr;
    };

    void DrawHud(bfrost::application::Hud& hud, const Flight& jet, const HudState& state);
    void DrawStartScreen(bfrost::application::Hud& hud, bfrost::u32 choice);

}  // namespace rimerun
