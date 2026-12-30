#pragma once

#include <base/types.h>

#include <cmath>
#include <numbers>

namespace rimerun
{

    class Noise
    {
    public:
        bfrost::f32 Next()
        {
            State ^= State << 13U;
            State ^= State >> 17U;
            State ^= State << 5U;
            return static_cast<bfrost::f32>(State >> 16U) / 32767.5F - 1.0F;
        }

    private:
        bfrost::u32 State = 0x2545F491U;
    };

    inline bfrost::f32 Tone(bfrost::f32 seconds, bfrost::f32 hertz)
    {
        return std::sin(seconds * hertz * 2.0F * std::numbers::pi_v<bfrost::f32>);
    }

}  // namespace rimerun
