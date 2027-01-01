#include "models.h"

#include "race/race.h"
#include "view/kit.h"
#include "view/landmarks.h"
#include "view/scenery.h"
#include "view/shapes.h"
#include "view/village.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace rimerun
{
    using bfrost::Color;
    using bfrost::f32;
    using bfrost::usize;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 CELL = GROUND_CELL;
        constexpr int CELLS = static_cast<int>(MAP_HALF * 2.0F / CELL);
        constexpr int GROWTH = 2;
        constexpr f32 DROWNED = -2.0F;
        constexpr f32 EDGE = MAP_HALF * 3.0F;
        constexpr Color WATER{24, 52, 68, 200};
        constexpr Color HOT{255, 196, 96, 100};
        constexpr Color NEXT_GATE{255, 150, 24, 100};
        constexpr Color OTHER_GATE{214, 220, 230, 100};
        constexpr usize RING_SIDES = 16;

        void Ring(Model& model, f32 width, Color tint)
        {
            constexpr f32 TURN = 2.0F * std::numbers::pi_v<f32> / static_cast<f32>(RING_SIDES);
            const auto corner = [width](usize at, f32 out, f32 z)
            {
                const f32 angle = static_cast<f32>(at) * TURN;
                const f32 radius = GATE_RADIUS + out * width;
                return Vec3{std::cos(angle) * radius, std::sin(angle) * radius, z * width * 0.5F};
            };

            for (usize side = 0; side < RING_SIDES; ++side)
            {
                Hull(model,
                     {corner(side, 0.0F, -1.0F), corner(side + 1, 0.0F, -1.0F), corner(side + 1, 1.0F, -1.0F),
                      corner(side, 1.0F, -1.0F), corner(side, 0.0F, 1.0F), corner(side + 1, 0.0F, 1.0F),
                      corner(side + 1, 1.0F, 1.0F), corner(side, 1.0F, 1.0F)},
                     {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4}, {3, 2, 6, 7}, {0, 3, 7, 4}, {1, 2, 6, 5}}, tint);
            }
        }

        class HeightGrid
        {
        public:
            explicit HeightGrid(const Terrain& terrain)
            {
                Points.reserve(SIDE * SIDE);
                for (int row = 0; row <= CELLS; ++row)
                {
                    for (int column = 0; column <= CELLS; ++column)
                    {
                        const f32 x = -MAP_HALF + static_cast<f32>(column) * CELL;
                        const f32 z = -MAP_HALF + static_cast<f32>(row) * CELL;
                        Points.emplace_back(x, terrain.Height(x, z), z);
                    }
                }
            }

            static usize IndexOf(int column, int row)
            {
                return static_cast<usize>(std::clamp(row, 0, CELLS)) * SIDE +
                       static_cast<usize>(std::clamp(column, 0, CELLS));
            }

            const Vec3& At(int column, int row) const
            {
                return Points[IndexOf(column, row)];
            }

        private:
            static constexpr usize SIDE = static_cast<usize>(CELLS) + 1;

        private:
            std::vector<Vec3> Points;
        };

        std::vector<Color> SlopeTints(const HeightGrid& grid)
        {
            std::vector<Color> tints;
            for (int row = 0; row <= CELLS; ++row)
            {
                for (int column = 0; column <= CELLS; ++column)
                {
                    const f32 east = grid.At(column + 1, row).y - grid.At(column - 1, row).y;
                    const f32 south = grid.At(column, row + 1).y - grid.At(column, row - 1).y;
                    tints.push_back(
                        TerrainTint(grid.At(column, row), glm::normalize(Vec3{-east, 2.0F * CELL, -south})));
                }
            }

            return tints;
        }

        void AddGround(Model& model, const HeightGrid& grid)
        {
            const std::vector<Color> tints = SlopeTints(grid);
            const auto corner = [&model, &grid, &tints](int column, int row)
            {
                model.Corners.push_back(grid.At(column, row));
                model.Tints.push_back(tints[HeightGrid::IndexOf(column, row)]);
            };

            for (int row = 0; row < CELLS; ++row)
            {
                for (int column = 0; column < CELLS; ++column)
                {
                    const f32 a = grid.At(column, row).y;
                    const f32 b = grid.At(column + 1, row).y;
                    const f32 c = grid.At(column + 1, row + 1).y;
                    const f32 d = grid.At(column, row + 1).y;
                    if (std::max({a, b, c, d}) < DROWNED)
                    {
                        continue;
                    }

                    const bool isSplitFromNear = std::abs(a - c) < std::abs(b - d);
                    corner(column, row);
                    corner(column, row + 1);
                    isSplitFromNear ? corner(column + 1, row + 1) : corner(column + 1, row);
                    isSplitFromNear ? corner(column, row) : corner(column + 1, row);
                    isSplitFromNear ? corner(column + 1, row + 1) : corner(column, row + 1);
                    corner(column + 1, isSplitFromNear ? row : row + 1);
                }
            }
        }

        void AddGrowth(Model& model, const Terrain& terrain, const Kit& kit, std::span<const Vec3> clearings,
                       const HeightGrid& grid, std::vector<Obstacle>* solids)
        {
            constexpr f32 SIZE = CELL * static_cast<f32>(GROWTH);
            for (int row = 0; row < CELLS; row += GROWTH)
            {
                for (int column = 0; column < CELLS; column += GROWTH)
                {
                    const std::array<f32, 4> corners{grid.At(column, row).y, grid.At(column + GROWTH, row).y,
                                                     grid.At(column + GROWTH, row + GROWTH).y,
                                                     grid.At(column, row + GROWTH).y};
                    const auto [low, high] = std::ranges::minmax(corners);
                    if (high < DROWNED)
                    {
                        continue;
                    }

                    Grow(model, terrain, kit, clearings,
                         {.Column = column / GROWTH,
                          .Row = row / GROWTH,
                          .Corner = grid.At(column, row),
                          .Size = SIZE,
                          .Slope = (high - low) / SIZE},
                         solids);
                }
            }
        }
    }  // namespace

    Model LandModel(const Terrain& terrain, const Kit& kit, bool isDetailed, std::vector<Obstacle>* solids)
    {
        Model model;
        const std::vector<Placement> village = Village(terrain);
        std::vector<Vec3> clearings;
        for (const Landmark& mark : Landmarks(terrain))
        {
            clearings.push_back(mark.Foot);
        }

        for (const Placement& placed : village)
        {
            clearings.push_back(placed.Foot);
        }

        const HeightGrid grid{terrain};
        AddGround(model, grid);
        const Kit simple{};
        AddGrowth(model, terrain, isDetailed ? kit : simple, clearings, grid, solids);

        AddLandmarks(model, terrain, kit, solids);
        for (const Placement& placed : village)
        {
            Stamp(model, kit, placed);
            Solidify(solids, kit, placed);
        }

        return model;
    }

    Model WaterModel()
    {
        Model model;
        const Vec3 a{-EDGE, SEA_LEVEL, -EDGE};
        const Vec3 b{EDGE, SEA_LEVEL, -EDGE};
        const Vec3 c{EDGE, SEA_LEVEL, EDGE};
        const Vec3 d{-EDGE, SEA_LEVEL, EDGE};
        Triangle(model, a, d, c, WATER);
        Triangle(model, a, c, b, WATER);
        return model;
    }

    Model NextGateModel()
    {
        Model model;
        Ring(model, 3.0F, NEXT_GATE);
        const f32 tip = GATE_RADIUS + 6.0F;
        const f32 top = tip + 12.0F;
        Hull(model, {{-6.0F, top, 0.0F}, {0.0F, top, 6.0F}, {6.0F, top, 0.0F}, {0.0F, top, -6.0F}, {0.0F, tip, 0.0F}},
             {{0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}, {0, 1, 2, 3}}, NEXT_GATE);
        return model;
    }

    Model OtherGateModel()
    {
        Model model;
        Ring(model, 1.2F, OTHER_GATE);
        return model;
    }

    Model FlameModel()
    {
        Model model;
        for (const f32 x : {-0.54F, 0.54F})
        {
            Hull(model,
                 {{x - 0.25F, 0.0F, 6.5F},
                  {x, 0.25F, 6.5F},
                  {x + 0.25F, 0.0F, 6.5F},
                  {x, -0.25F, 6.5F},
                  {x, 0.0F, 9.0F}},
                 {{0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}, {0, 1, 2, 3}}, HOT);
        }

        return model;
    }

}  // namespace rimerun
