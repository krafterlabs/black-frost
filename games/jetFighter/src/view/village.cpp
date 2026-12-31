#include "view/village.h"

#include "view/landmarks.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::usize;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 QUARTER = 0.5F * std::numbers::pi_v<f32>;
        constexpr f32 STEEPEST = 4.0F;
        constexpr std::array<Prop, 3> HOUSES{Prop::HouseRed, Prop::HouseYellow, Prop::HouseWhite};

        bool IsBuildable(const Terrain& terrain, const Vec3& at)
        {
            constexpr f32 HALF = 6.0F;
            const std::array<f32, 4> corners{terrain.Height(at.x - HALF, at.z), terrain.Height(at.x + HALF, at.z),
                                             terrain.Height(at.x, at.z - HALF), terrain.Height(at.x, at.z + HALF)};
            const auto [low, high] = std::ranges::minmax(corners);
            return at.y > 3.0F && high - low < STEEPEST * 2.0F;
        }

        f32 WaterEdge(const Terrain& terrain, f32 z, f32 side)
        {
            const f32 centre = Terrain::ChannelCentre(z);
            f32 out = 0.0F;
            while (out < 700.0F && terrain.Height(centre + side * out, z) < 0.0F)
            {
                out += 2.0F;
            }

            return centre + side * out;
        }

        void Harbour(std::vector<Placement>& village, const Terrain& terrain, f32 z, f32 side)
        {
            const f32 edge = WaterEdge(terrain, z, side);
            const f32 yaw = side * QUARTER;
            village.push_back({.Of = Prop::Dock, .Foot = {edge - side * 10.0F, 0.0F, z}, .Yaw = yaw});
            village.push_back(
                {.Of = Prop::Boathouse, .Foot = {WaterEdge(terrain, z + 34.0F, side), 0.0F, z + 34.0F}, .Yaw = yaw});
            for (const f32 along : {-9.0F, 12.0F})
            {
                const f32 x = WaterEdge(terrain, z + along, side) - side * 16.0F;
                village.push_back({.Of = Prop::Boat, .Foot = {x, 0.0F, z + along}, .Yaw = yaw + along * 0.02F});
            }
        }

        void Houses(std::vector<Placement>& village, const Terrain& terrain, f32 z, f32 side)
        {
            for (int at = 0; at < 8; ++at)
            {
                const f32 along = z + static_cast<f32>(at - 4) * 24.0F;
                const f32 inland = 24.0F + static_cast<f32>(at % 3) * 22.0F;
                Vec3 foot{WaterEdge(terrain, along, side) + side * inland, 0.0F, along};
                foot.y = terrain.Height(foot.x, foot.z);
                if (IsBuildable(terrain, foot))
                {
                    village.push_back(
                        {.Of = HOUSES[static_cast<usize>(at) % HOUSES.size()], .Foot = foot, .Yaw = side * QUARTER});
                }
            }
        }
    }  // namespace

    std::vector<Placement> Village(const Terrain& terrain)
    {
        std::vector<Placement> village;
        for (const auto& [z, side] : {std::pair{200.0F, -1.0F}, std::pair{-1100.0F, 1.0F}, std::pair{1500.0F, 1.0F}})
        {
            Houses(village, terrain, z, side);
            Harbour(village, terrain, z, side);
        }

        return village;
    }

}  // namespace rimerun
