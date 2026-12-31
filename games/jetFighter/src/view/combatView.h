#pragma once

#include "combat/sortie.h"

#include <engine.h>

#include <array>

namespace rimerun
{

    class CombatView
    {
    public:
        void Start(bfrost::application::GameContext& context);
        void Show(bfrost::world::World& world, const Sortie& sortie, const Aircraft& player);
        void Hide(bfrost::world::World& world);

    private:
        void ShowEnemies(bfrost::world::World& world, const Sortie& sortie, const Aircraft& player);
        void ShowLock(bfrost::world::World& world, const Sortie& sortie, const Aircraft& player);
        void ShowProjectiles(bfrost::world::World& world, const Sortie& sortie);

    private:
        std::array<bfrost::world::EntityId, ENEMY_COUNT> Enemies{};
        std::array<bfrost::world::EntityId, ENEMY_COUNT> Markers{};
        std::array<bfrost::world::EntityId, SHOT_COUNT> Shots{};
        std::array<bfrost::world::EntityId, MISSILE_COUNT> Missiles{};
        std::array<bfrost::world::EntityId, FLARE_COUNT> Flares{};
        std::array<bfrost::world::EntityId, BLAST_COUNT> Blasts{};
        bfrost::world::EntityId Lock;
        bfrost::world::ModelId Fighter;
        bfrost::world::ModelId Ace;
        bfrost::world::ModelId Tracer;
        bfrost::world::ModelId HostileTracer;
        bfrost::world::ModelId Locking;
        bfrost::world::ModelId Locked;
    };

}  // namespace rimerun
