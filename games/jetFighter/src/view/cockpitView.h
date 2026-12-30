#pragma once

#include "flight/flight.h"

#include <engine.h>

namespace rimerun
{

    class CockpitView
    {
    public:
        void Start(bfrost::application::GameContext& context);
        void Show(bfrost::world::World& world, const Flight& jet, const bfrost::renderer::Camera& camera,
                  bool isFlying);

    private:
        bfrost::world::EntityId Frame;
    };

}  // namespace rimerun
