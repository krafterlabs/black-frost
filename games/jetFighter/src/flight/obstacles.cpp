#include "flight/obstacles.h"

#include <algorithm>
#include <cmath>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::usize;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 CELL = 32.0F;
        constexpr f32 WIDEST_MARGIN = 4.0F;
        constexpr int ACROSS = static_cast<int>(MAP_HALF * 2.0F / CELL);

        int CellOf(f32 at)
        {
            return std::clamp(static_cast<int>((at + MAP_HALF) / CELL), 0, ACROSS - 1);
        }
    }  // namespace

    Obstacles::Obstacles() : Cells(static_cast<usize>(ACROSS * ACROSS)) {}

    void Obstacles::Add(const Obstacle& obstacle)
    {
        const f32 reach = obstacle.Radius + WIDEST_MARGIN;
        for (int row = CellOf(obstacle.Foot.z - reach); row <= CellOf(obstacle.Foot.z + reach); ++row)
        {
            for (int column = CellOf(obstacle.Foot.x - reach); column <= CellOf(obstacle.Foot.x + reach); ++column)
            {
                Cells[static_cast<usize>(row * ACROSS + column)].push_back(obstacle);
            }
        }

        ++Total;
    }

    bool Obstacles::Hits(const Vec3& at, f32 margin) const
    {
        const f32 allowed = std::min(margin, WIDEST_MARGIN);
        const auto& cell = Cells[static_cast<usize>(CellOf(at.z) * ACROSS + CellOf(at.x))];
        return std::ranges::any_of(cell,
                                   [&at, allowed](const Obstacle& obstacle)
                                   {
                                       const f32 above = at.y - obstacle.Foot.y;
                                       return above >= -allowed && above <= obstacle.Height + allowed &&
                                              std::hypot(at.x - obstacle.Foot.x, at.z - obstacle.Foot.z) <=
                                                  obstacle.Radius + allowed;
                                   });
    }

}  // namespace rimerun
