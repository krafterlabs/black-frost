#pragma once

#include "view/kit.h"
#include "view/plants.h"

#include <span>

namespace rimerun
{

    struct Site
    {
    public:
        bfrost::f32 Height = 0.0F;
        bfrost::f32 Slope = 0.0F;
        bfrost::f32 Cover = 0.0F;
        bfrost::f32 Pick = 0.0F;
    };

    struct Cell
    {
    public:
        int Column = 0;
        int Row = 0;
        bfrost::Vec3 Corner{0.0F};
        bfrost::f32 Size = 0.0F;
        bfrost::f32 Slope = 0.0F;
    };

    bfrost::f32 Chance(int x, int z, int salt);
    bfrost::Color Shade(bfrost::Color tint, bfrost::f32 by);
    bfrost::Color GroundTint(const bfrost::Vec3& middle, bfrost::f32 up, bfrost::f32 chance);
    Plant ChoosePlant(const Site& site);
    void Grow(Model& model, const Terrain& terrain, const Kit& kit, std::span<const bfrost::Vec3> clearings,
              const Cell& cell);

}  // namespace rimerun
