#include "terrain.h"

#include <algorithm>
#include <cmath>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::u32;

    namespace
    {
        constexpr f32 SEA_BED = -25.0F;
        constexpr f32 WARP = 220.0F;
        constexpr f32 PEAK = 260.0F;
        constexpr f32 CRAG = 90.0F;
        constexpr int OCTAVES = 3;
        constexpr f32 ROUNDING = 0.02F;

        f32 Corner(u32 seed, f32 x, f32 z)
        {
            u32 hash = seed ^ (static_cast<u32>(static_cast<int>(x)) * 0x27D4EB2DU) ^
                       (static_cast<u32>(static_cast<int>(z)) * 0x165667B1U);
            hash = (hash ^ (hash >> 15U)) * 0x2C1B3C6DU;
            hash ^= hash >> 13U;
            return static_cast<f32>(hash % 1024U) / 1023.0F;
        }
    }  // namespace

    f32 Terrain::Noise(f32 x, f32 z) const
    {
        const f32 left = std::floor(x);
        const f32 back = std::floor(z);
        const f32 u = glm::smoothstep(0.0F, 1.0F, x - left);
        const f32 v = glm::smoothstep(0.0F, 1.0F, z - back);
        const f32 near = glm::mix(Corner(Seed, left, back), Corner(Seed, left + 1.0F, back), u);
        const f32 far = glm::mix(Corner(Seed, left, back + 1.0F), Corner(Seed, left + 1.0F, back + 1.0F), u);
        return glm::mix(near, far, v);
    }

    f32 Terrain::Ridges(f32 x, f32 z) const
    {
        f32 sum = 0.0F;
        f32 total = 0.0F;
        f32 weight = 1.0F;
        f32 scale = 560.0F;
        f32 share = 1.0F;
        for (int octave = 0; octave < OCTAVES; ++octave)
        {
            const f32 across = Noise(x / scale, z / scale) * 2.0F - 1.0F;
            const f32 crest = std::sqrt(1.0F + ROUNDING);
            const f32 fold = (crest - std::sqrt(across * across + ROUNDING)) / (crest - std::sqrt(ROUNDING));
            const f32 ridge = fold * fold;
            sum += ridge * share * weight;
            total += share;
            weight = std::min(ridge * 1.6F + 0.2F, 1.0F);
            scale *= 0.44F;
            share *= 0.5F;
        }

        return sum / total;
    }

    f32 Terrain::ChannelCentre(f32 z)
    {
        return std::sin(z * 0.0017F) * 340.0F + std::sin(z * 0.0041F) * 110.0F;
    }

    f32 Terrain::TrailOffset(f32 z)
    {
        return 92.0F + std::sin(z * 0.021F) * 9.0F + std::sin(z * 0.057F) * 3.0F;
    }

    f32 Terrain::Height(f32 x, f32 z) const
    {
        if (std::max(std::abs(x), std::abs(z)) > MAP_HALF)
        {
            return SEA_BED;
        }

        const f32 warpX = x + (Noise(x / 340.0F + 11.0F, z / 340.0F) - 0.5F) * WARP;
        const f32 warpZ = z + (Noise(x / 340.0F, z / 340.0F + 23.0F) - 0.5F) * WARP;
        const f32 broad = Noise(x / 900.0F, z / 900.0F);
        const f32 mass = glm::smoothstep(0.22F, 0.68F, Noise(x / 1100.0F + 17.0F, z / 1100.0F + 31.0F));
        const f32 detail = Noise(x / 70.0F, z / 70.0F);
        const f32 out = std::abs(x - ChannelCentre(z));
        const f32 shelf = glm::mix(SEA_BED, 6.0F + detail * 8.0F, glm::smoothstep(30.0F, 80.0F, out));
        const f32 peaks = 250.0F + broad * 90.0F + Ridges(warpX, warpZ) * (320.0F + mass * PEAK) + detail * 14.0F;
        const f32 ragged = (Noise(x / 150.0F + 5.0F, z / 150.0F) - 0.5F) * 190.0F;
        const f32 climb = glm::smoothstep(105.0F, 540.0F, out + ragged * glm::smoothstep(105.0F, 210.0F, out));
        const f32 crags = (Ridges(warpX * 3.5F, warpZ * 3.5F) - 0.5F) * CRAG * climb;
        return glm::mix(shelf, peaks, climb) + crags;
    }

    f32 Terrain::Drawn(f32 x, f32 z) const
    {
        const f32 left = std::floor(x / GROUND_CELL) * GROUND_CELL;
        const f32 back = std::floor(z / GROUND_CELL) * GROUND_CELL;
        const f32 u = (x - left) / GROUND_CELL;
        const f32 v = (z - back) / GROUND_CELL;
        const f32 a = Height(left, back);
        const f32 b = Height(left + GROUND_CELL, back);
        const f32 c = Height(left + GROUND_CELL, back + GROUND_CELL);
        const f32 d = Height(left, back + GROUND_CELL);
        if (std::abs(a - c) < std::abs(b - d))
        {
            return u > v ? a + (b - a) * u + (c - b) * v : a + (c - d) * u + (d - a) * v;
        }

        return u + v <= 1.0F ? a + (b - a) * u + (d - a) * v : c + (d - c) * (1.0F - u) + (b - c) * (1.0F - v);
    }

    f32 Terrain::Surface(f32 x, f32 z) const
    {
        return std::max(Drawn(x, z), SEA_LEVEL);
    }

}  // namespace rimerun
