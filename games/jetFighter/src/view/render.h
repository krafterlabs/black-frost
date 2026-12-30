#pragma once

#include "view/noise.h"
#include "view/sounds.h"

#include <algorithm>

namespace rimerun
{

    template <typename Wave>
    std::vector<bfrost::f32> Render(bfrost::f32 length, Wave wave)
    {
        std::vector<bfrost::f32> samples(static_cast<bfrost::usize>(length * static_cast<bfrost::f32>(SOUND_RATE)));
        Noise noise;
        bfrost::f32 body = 0.0F;
        for (bfrost::usize at = 0; at < samples.size(); ++at)
        {
            const bfrost::f32 seconds = static_cast<bfrost::f32>(at) / static_cast<bfrost::f32>(SOUND_RATE);
            body += (noise.Next() - body) * 0.25F;
            samples[at] = std::clamp(wave(seconds, body), -1.0F, 1.0F);
        }

        return samples;
    }

}  // namespace rimerun
