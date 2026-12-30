#pragma once

#include "view/models.h"

namespace rimerun
{

    enum class Plant
    {
        None,
        Spruce,
        Pine,
        Birch,
        Shrub,
        Rock
    };

    struct Band
    {
    public:
        bfrost::f32 Low = 0.0F;
        bfrost::f32 High = 1.0F;
        bfrost::f32 LowRadius = 1.0F;
        bfrost::f32 HighRadius = 0.0F;
        int Sides = 5;
    };

    void Frustum(Model& model, const bfrost::Vec3& foot, const Band& band, bfrost::Color tint);
    void AddPlant(Model& model, Plant plant, const bfrost::Vec3& foot, bfrost::f32 size, bfrost::f32 pick);

}  // namespace rimerun
