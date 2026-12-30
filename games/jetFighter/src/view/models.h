#pragma once

#include "flight/terrain.h"

#include <math/types/types.h>

#include <vector>

namespace rimerun
{

    struct Model
    {
    public:
        std::vector<bfrost::Vec3> Corners;
        std::vector<bfrost::Color> Tints;
    };

    Model LandModel(const Terrain& terrain);
    Model WaterModel();
    Model FlameModel();

}  // namespace rimerun
