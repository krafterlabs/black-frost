#pragma once

#include <base/types.h>

#include <vector>

namespace bfrost::runtime
{

    constexpr u32 SPLASH_SOUND_RATE = 44'100;

    std::vector<f32> SplashSoundSamples();

}  // namespace bfrost::runtime
