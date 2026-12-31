#pragma once

#include "combat/sortie.h"
#include "flight/flight.h"
#include "view/show.h"

#include <engine.h>

namespace rimerun
{

    void DrawSortie(bfrost::application::Hud& hud, const Flight& jet, const Sortie& sortie, const Show& show,
                    const bfrost::renderer::Camera* view = nullptr);
    void DrawSortieResult(bfrost::application::Hud& hud, const Sortie& sortie, bfrost::f32 seconds, const Show& show);

}  // namespace rimerun
