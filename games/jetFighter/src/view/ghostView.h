#pragma once

#include "flight/flight.h"
#include "race/ghost.h"
#include "race/race.h"

#include <engine.h>

namespace rimerun
{

    class GhostView
    {
    public:
        void Start(bfrost::application::GameContext& context);
        void Show(bfrost::world::World& world, const Flight& jet, const Race* run);

    private:
        Ghost Fastest;
        bfrost::world::EntityId Phantom;
    };

}  // namespace rimerun
