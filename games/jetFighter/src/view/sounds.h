#pragma once

#include <base/types.h>

#include <vector>

namespace rimerun
{

    constexpr bfrost::u32 SOUND_RATE = 22'050;

    std::vector<bfrost::f32> EngineSamples();
    std::vector<bfrost::f32> CrashSamples();

}  // namespace rimerun
