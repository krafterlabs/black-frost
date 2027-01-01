#pragma once

#include <math/types/types.h>

namespace rimerun
{

    constexpr bfrost::f32 SEA_LEVEL = 0.0F;
    constexpr bfrost::f32 MAP_HALF = 3200.0F;
    constexpr bfrost::f32 GROUND_CELL = 16.0F;

    class Terrain
    {
    public:
        explicit Terrain(bfrost::u32 seed) : Seed(seed) {}

        bfrost::f32 Height(bfrost::f32 x, bfrost::f32 z) const;
        bfrost::f32 Drawn(bfrost::f32 x, bfrost::f32 z) const;
        bfrost::f32 Surface(bfrost::f32 x, bfrost::f32 z) const;
        static bfrost::f32 ChannelCentre(bfrost::f32 z);
        static bfrost::f32 TrailOffset(bfrost::f32 z);

    private:
        bfrost::f32 Noise(bfrost::f32 x, bfrost::f32 z) const;
        bfrost::f32 Ridges(bfrost::f32 x, bfrost::f32 z) const;

    private:
        bfrost::u32 Seed;
    };

}  // namespace rimerun
