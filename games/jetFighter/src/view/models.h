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

    struct Kit;

    Model LandModel(const Terrain& terrain, const Kit& kit, bool isDetailed = true);
    Model WaterModel();
    Model FlameModel();
    Model NextGateModel();
    Model OtherGateModel();

}  // namespace rimerun
