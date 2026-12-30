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

    f32 Terrain::ChannelCentre(f32 z)
    {
        return std::sin(z * 0.0017F) * 340.0F + std::sin(z * 0.0041F) * 110.0F;
    }

    f32 Terrain::Height(f32 x, f32 z) const
    {
        if (std::max(std::abs(x), std::abs(z)) > MAP_HALF)
        {
            return SEA_BED;
        }

        const f32 broad = Noise(x / 620.0F, z / 620.0F);
        const f32 ridge = 1.0F - std::abs(Noise(x / 230.0F, z / 230.0F) * 2.0F - 1.0F);
        const f32 detail = Noise(x / 70.0F, z / 70.0F);
        const f32 hills = broad * broad * 330.0F + ridge * ridge * broad * 160.0F + detail * 18.0F - 22.0F;
        const f32 wall = glm::smoothstep(70.0F, 420.0F, std::abs(x - ChannelCentre(z)));
        return glm::mix(SEA_BED, hills, wall);
    }

    f32 Terrain::Surface(f32 x, f32 z) const
    {
        return std::max(Height(x, z), SEA_LEVEL);
    }

}  // namespace rimerun
