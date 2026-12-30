#include "models.h"

#include "race/race.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <numbers>

namespace rimerun
{
    using bfrost::Color;
    using bfrost::f32;
    using bfrost::u32;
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
        constexpr Color OTHER_GATE{120, 190, 225, 100};
        constexpr usize RING_SIDES = 16;

        void Triangle(Model& model, const Vec3& a, const Vec3& b, const Vec3& c, Color tint)
        {
            model.Corners.insert(model.Corners.end(), {a, b, c});
            model.Tints.insert(model.Tints.end(), {tint, tint, tint});
        }

        void Hull(Model& model, std::initializer_list<Vec3> points,
                  std::initializer_list<std::initializer_list<usize>> faces, Color tint)
        {
            Vec3 middle{0.0F};
            for (const Vec3& point : points)
            {
                middle += point / static_cast<f32>(points.size());
            }

            for (const std::initializer_list<usize>& face : faces)
            {
                const usize* corner = face.begin();
                const Vec3& a = points.begin()[corner[0]];
                for (usize at = 1; at + 1 < face.size(); ++at)
                {
                    const Vec3& b = points.begin()[corner[at]];
                    const Vec3& c = points.begin()[corner[at + 1]];
                    const bool isOutward = glm::dot(glm::cross(b - a, c - a), a - middle) > 0.0F;
                    Triangle(model, a, isOutward ? b : c, isOutward ? c : b, tint);
                }
            }
        }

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

        f32 Chance(int x, int z, int salt)
        {
            u32 hash = static_cast<u32>(x) * 0x9E3779B1U ^ static_cast<u32>(z) * 0x85EBCA77U ^ static_cast<u32>(salt);
            hash = (hash ^ (hash >> 16U)) * 0x2C1B3C6DU;
            return static_cast<f32>((hash >> 8U) % 1000U) / 1000.0F;
        }

        Color Shade(Color tint, f32 by)
        {
            const auto scale = [by](bfrost::u8 value)
            {
                return static_cast<bfrost::u8>(std::clamp(static_cast<f32>(value) * by, 0.0F, 255.0F));
            };

            return {scale(tint.R), scale(tint.G), scale(tint.B), tint.A};
        }

        Color Ground(f32 height, f32 slope, f32 chance)
        {
            Color tint{62, 92, 48};
            if (height < 5.0F)
            {
                tint = {150, 132, 98};
            }
            else if (height > 215.0F && slope < 1.1F)
            {
                tint = {232, 236, 244};
            }
            else if (slope > 0.85F || height > 180.0F)
            {
                tint = {104, 96, 92};
            }
            else if (chance > 0.72F)
            {
                tint = {128, 116, 52};
            }

            return Shade(tint, 0.88F + chance * 0.24F);
        }

        void Tree(Model& model, const Vec3& foot, f32 size, Color tint)
        {
            const Vec3 tip = foot + Vec3{0.0F, size, 0.0F};
            const f32 half = size * 0.32F;
            const Vec3 a = foot + Vec3{-half, 0.0F, half};
            const Vec3 b = foot + Vec3{half, 0.0F, half};
            const Vec3 c = foot + Vec3{half, 0.0F, -half};
            const Vec3 d = foot + Vec3{-half, 0.0F, -half};
            Triangle(model, a, b, tip, tint);
            Triangle(model, b, c, tip, tint);
            Triangle(model, c, d, tip, tint);
            Triangle(model, d, a, tip, tint);
        }

        void Forest(Model& model, const Terrain& terrain, int column, int row)
        {
            for (int tree = 0; tree < 5; ++tree)
            {
                const f32 x = -MAP_HALF + (static_cast<f32>(column) + Chance(column, row, tree * 3 + 1)) * CELL;
                const f32 z = -MAP_HALF + (static_cast<f32>(row) + Chance(column, row, tree * 3 + 2)) * CELL;
                const f32 height = terrain.Height(x, z);
                if (height < 5.0F || height > 150.0F)
                {
                    continue;
                }

                const f32 pick = Chance(column, row, tree * 3 + 3);
                const Color autumn = pick > 0.86F ? Color{172, 92, 36} : Color{38, 74, 44};
                Tree(model, {x, height - 1.0F, z}, 7.0F + pick * 7.0F, Shade(autumn, 0.8F + pick * 0.4F));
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

                const f32 slope = (top - std::min({a.y, b.y, c.y, d.y})) / CELL;
                const f32 middle = (a.y + b.y + c.y + d.y) * 0.25F;
                Triangle(model, a, d, c, Ground(middle, slope, Chance(column, row, 0)));
                Triangle(model, a, c, b, Ground(middle, slope, Chance(column, row, 99)));
                if (slope < 0.85F)
                {
                    Forest(model, terrain, column, row);
                }
            }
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
