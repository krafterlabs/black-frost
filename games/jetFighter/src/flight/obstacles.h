#pragma once

#include "flight/terrain.h"

#include <math/types/types.h>

#include <vector>

namespace rimerun
{

    struct Obstacle
    {
    public:
        bfrost::Vec3 Foot{0.0F};
        bfrost::f32 Radius = 0.0F;
        bfrost::f32 Height = 0.0F;
    };

    class Obstacles
    {
    public:
        Obstacles();

        void Add(const Obstacle& obstacle);
        bool Hits(const bfrost::Vec3& at, bfrost::f32 margin) const;

        bfrost::usize Count() const
        {
            return Total;
        }

    private:
        std::vector<std::vector<Obstacle>> Cells;
        bfrost::usize Total = 0;
    };

}  // namespace rimerun
