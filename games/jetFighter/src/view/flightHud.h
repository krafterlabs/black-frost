#pragma once

#include "combat/sortie.h"
#include "flight/flight.h"
#include "race/race.h"

#include <engine.h>

namespace rimerun
{

    void DrawHeading(bfrost::application::Hud& hud, const Flight& jet);
    void DrawScales(bfrost::application::Hud& hud, const Flight& jet);
    void DrawSight(bfrost::application::Hud& hud);
    void DrawRadar(bfrost::application::Hud& hud, const Flight& jet, const Race* run, const Sortie* fight);

}  // namespace rimerun
