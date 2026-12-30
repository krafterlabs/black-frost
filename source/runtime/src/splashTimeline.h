#pragma once

#include <base/types.h>

#include <algorithm>

namespace bfrost::runtime
{

    constexpr f32 RIM_START = 0.15F;
    constexpr f32 RIM_STEP = 0.09F;
    constexpr f32 RIM_SECONDS = 0.6F;
    constexpr f32 LOCK_AT = 1.2F;
    constexpr f32 SPIKE_START[] = {1.35F, 1.42F, 1.5F};
    constexpr f32 SPIKE_SECONDS = 0.4F;
    constexpr f32 IMPACT_AT = 1.9F;
    constexpr f32 NAME_AT = 2.3F;
    constexpr f32 SUBTITLE_AT = 2.7F;
    constexpr f32 SWEEP_AT = 3.0F;
    constexpr f32 SWEEP_SECONDS = 0.8F;
    constexpr f32 EXIT_AT = 4.4F;
    constexpr f32 END_AT = 5.0F;

    inline f32 Progress(f32 time, f32 start, f32 end)
    {
        return std::clamp((time - start) / (end - start), 0.0F, 1.0F);
    }

}  // namespace bfrost::runtime
