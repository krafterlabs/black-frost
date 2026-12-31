#pragma once

#include "combat/sortie.h"
#include "flight/flight.h"
#include "race/race.h"
#include "view/show.h"

#include <engine.h>

namespace rimerun
{

    struct HudState
    {
    public:
        const Show& Fx;
        bfrost::f32 Seconds = 0.0F;
        bool IsPaused = false;
        const Race* Run = nullptr;
        const Sortie* Fight = nullptr;
        const bfrost::renderer::Camera* View = nullptr;
        bool IsGroundClose = false;
    };

    void DrawHud(bfrost::application::Hud& hud, const Flight& jet, const HudState& state);
    void DrawLoading(bfrost::application::Hud& hud, bfrost::f32 part);
    void DrawStartScreen(bfrost::application::Hud& hud, bfrost::u32 choice, std::optional<bfrost::f32> best,
                         const Show& show);
    void DrawFinish(bfrost::application::Hud& hud, const Race& race, const Show& show);
    void DrawPause(bfrost::application::Hud& hud, const HudState& state);

}  // namespace rimerun
