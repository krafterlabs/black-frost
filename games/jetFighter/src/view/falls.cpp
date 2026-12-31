#include "view/falls.h"

#include "view/shapes.h"

#include <array>
#include <cmath>
#include <utility>

namespace rimerun
{
    using bfrost::Color;
    using bfrost::f32;
    using bfrost::usize;
    using bfrost::Vec3;

    namespace
    {
        constexpr Color FOAMING{220, 235, 245, FALLS_MARK};
        constexpr f32 TOP = 420.0F;
        constexpr f32 FOOT = 50.0F;
        constexpr f32 STEP = 5.0F;
        constexpr f32 LIFT = 3.0F;
        constexpr f32 MESH = 16.0F;
        constexpr usize STRIPS = 4;
        constexpr std::array<std::pair<f32, f32>, 6> PLACES{
            {{950.0F, 1.0F}, {420.0F, -1.0F}, {-260.0F, 1.0F}, {-760.0F, -1.0F}, {-1500.0F, -1.0F}, {1700.0F, 1.0F}}};

        f32 Drawn(const Terrain& terrain, f32 x, f32 z)
        {
            const f32 left = std::floor(x / MESH) * MESH;
            const f32 back = std::floor(z / MESH) * MESH;
            const f32 u = (x - left) / MESH;
            const f32 v = (z - back) / MESH;
            const f32 a = terrain.Height(left, back);
            const f32 b = terrain.Height(left + MESH, back);
            const f32 c = terrain.Height(left + MESH, back + MESH);
            const f32 d = terrain.Height(left, back + MESH);
            if (std::abs(a - c) < std::abs(b - d))
            {
                return u > v ? a + (b - a) * u + (c - b) * v : a + (c - d) * u + (d - a) * v;
            }

            return u + v <= 1.0F ? a + (b - a) * u + (d - a) * v : c + (d - c) * (1.0F - u) + (b - c) * (1.0F - v);
        }

        using Row = std::array<Vec3, STRIPS + 1>;

        Row Across(const Terrain& terrain, f32 z, f32 side, f32 out)
        {
            const f32 along = z + std::sin(out * 0.045F) * 9.0F;
            const f32 x = Terrain::ChannelCentre(z) + side * out;
            const f32 half = glm::mix(2.5F, 9.0F, glm::smoothstep(105.0F, 260.0F, out));
            Row row;
            for (usize at = 0; at <= STRIPS; ++at)
            {
                const f32 over = along - half + 2.0F * half * static_cast<f32>(at) / static_cast<f32>(STRIPS);
                row[at] = {x, std::max(Drawn(terrain, x, over), SEA_LEVEL) + LIFT, over};
            }

            return row;
        }
    }  // namespace

    Model FallsModel(const Terrain& terrain)
    {
        Model model;
        for (const auto& [z, side] : PLACES)
        {
            Row above = Across(terrain, z, side, TOP);
            for (f32 out = TOP - STEP; out >= FOOT; out -= STEP)
            {
                const Row below = Across(terrain, z, side, out);
                const Row& first = side > 0.0F ? below : above;
                const Row& second = side > 0.0F ? above : below;
                for (usize at = 0; at < STRIPS; ++at)
                {
                    Triangle(model, first[at], first[at + 1], second[at + 1], FOAMING);
                    Triangle(model, first[at], second[at + 1], second[at], FOAMING);
                }

                above = below;
            }
        }

        return model;
    }

}  // namespace rimerun
