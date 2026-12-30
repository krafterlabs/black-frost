#pragma once

#include "race/race.h"

#include <engine.h>

#include <array>

namespace rimerun
{

    class GateMarkers
    {
    public:
        void Start(bfrost::application::GameContext& context, const Race& race);
        void ShowRace(bfrost::world::World& world, bfrost::usize passed);
        void ShowAll(bfrost::world::World& world);
        void Hide(bfrost::world::World& world);

    private:
        void Set(bfrost::world::World& world, bfrost::usize gate, bfrost::world::ModelId model, bool isHidden);

    private:
        std::array<bfrost::world::EntityId, GATE_COUNT> Gates{};
        bfrost::world::ModelId Next;
        bfrost::world::ModelId Other;
    };

}  // namespace rimerun
