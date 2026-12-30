#include "models.h"

#include "race/race.h"
#include "view/landmarks.h"
#include "view/scenery.h"
#include "view/shapes.h"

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
        constexpr f32 CELL = 32.0F;
        constexpr int CELLS = static_cast<int>(MAP_HALF * 2.0F / CELL);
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
    }  // namespace

    Model LandModel(const Terrain& terrain)
    {
        Model model;
        const auto at = [&terrain](int column, int row)
        {
            const f32 x = -MAP_HALF + static_cast<f32>(column) * CELL;
            const f32 z = -MAP_HALF + static_cast<f32>(row) * CELL;
            return Vec3{x, terrain.Height(x, z), z};
        };

        const auto ground = [&model](const Vec3& a, const Vec3& b, const Vec3& c, f32 chance)
        {
            const Vec3 normal = glm::normalize(glm::cross(b - a, c - a));
            const Vec3 middle = (a + b + c) / 3.0F;
            Triangle(model, a, b, c, GroundTint(middle, normal.y, chance));
        };

        const auto landmarks = Landmarks(terrain);

        for (int row = 0; row < CELLS; ++row)
        {
            for (int column = 0; column < CELLS; ++column)
            {
                const Vec3 a = at(column, row);
                const Vec3 b = at(column + 1, row);
                const Vec3 c = at(column + 1, row + 1);
                const Vec3 d = at(column, row + 1);
                const f32 top = std::max({a.y, b.y, c.y, d.y});
                if (top < -2.0F)
                {
                    continue;
                }

                const f32 first = Chance(column, row, 0);
                const f32 second = Chance(column, row, 99);
                if (std::abs(a.y - c.y) < std::abs(b.y - d.y))
                {
                    ground(a, d, c, first);
                    ground(a, c, b, second);
                }
                else
                {
                    ground(a, d, b, first);
                    ground(b, d, c, second);
                }

                const f32 slope = (top - std::min({a.y, b.y, c.y, d.y})) / CELL;
                Grow(model, terrain, landmarks,
                     {.Column = column, .Row = row, .Corner = a, .Size = CELL, .Slope = slope});
            }
        }

        AddLandmarks(model, terrain);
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
        for (const f32 x : {-0.7F, 0.7F})
        {
            Hull(model,
                 {{x - 0.25F, 0.0F, 4.9F},
                  {x, 0.25F, 4.9F},
                  {x + 0.25F, 0.0F, 4.9F},
                  {x, -0.25F, 4.9F},
                  {x, 0.0F, 7.4F}},
                 {{0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}, {0, 1, 2, 3}}, HOT);
        }

        return model;
    }

}  // namespace rimerun
