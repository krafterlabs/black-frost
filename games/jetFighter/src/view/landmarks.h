#pragma once

#include "view/models.h"

#include <array>
#include <vector>

namespace rimerun
{

    enum class LandmarkKind
    {
        Lighthouse,
        Watchtower,
        Stones
    };

    struct Landmark
    {
    public:
        LandmarkKind Kind = LandmarkKind::Lighthouse;
        bfrost::Vec3 Foot{0.0F};
    };

    struct Kit;
    struct Obstacle;

    std::array<Landmark, 3> Landmarks(const Terrain& terrain);
    void AddLandmarks(Model& model, const Terrain& terrain, const Kit& kit,
                      std::vector<Obstacle>* solids = nullptr);

}  // namespace rimerun
