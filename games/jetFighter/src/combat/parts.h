#pragma once

#include "combat/sortie.h"

#include <algorithm>
#include <cmath>

namespace rimerun
{

    template <typename Items>
    auto* FindSpare(Items& items)
    {
        const auto spare = std::ranges::find_if(items, [](const auto& item) { return item.Life <= 0.0F; });
        return spare == items.end() ? nullptr : &*spare;
    }

    inline bfrost::f32 AngleBetween(bfrost::Vec3 ahead, bfrost::Vec3 to)
    {
        return std::acos(std::clamp(glm::dot(ahead, glm::normalize(to)), -1.0F, 1.0F));
    }

    void Say(Sortie& sortie, std::string_view message);
    void Raise(Sortie& sortie, Cue cue);
    void Explode(Sortie& sortie, bfrost::Vec3 at, bfrost::f32 size);
    void DamageEnemy(Sortie& sortie, bfrost::usize enemy, bfrost::f32 damage);
    void Fire(Sortie& sortie, const Shot& shot);

    void StepEnemies(Sortie& sortie, const Aircraft& player, const Terrain& terrain, bfrost::f32 seconds);
    void StepWeapons(Sortie& sortie, const Aircraft& player, const Triggers& triggers, const Terrain& terrain,
                     bfrost::f32 seconds);
    void StepProjectiles(Sortie& sortie, const Aircraft& player, const Terrain& terrain, bfrost::f32 seconds);

}  // namespace rimerun
