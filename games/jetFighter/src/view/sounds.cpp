#include "view/sounds.h"

#include <cmath>
#include <numbers>

namespace rimerun
{
    namespace
    {
        using bfrost::f32;
        using bfrost::u32;

        class Noise
        {
        public:
            f32 Next()
            {
                State ^= State << 13U;
                State ^= State >> 17U;
                State ^= State << 5U;
                return static_cast<f32>(State >> 16U) / 32767.5F - 1.0F;
            }

        private:
            u32 State = 0x2545F491U;
        };

        f32 Tone(f32 seconds, f32 hertz)
        {
            return std::sin(seconds * hertz * 2.0F * std::numbers::pi_v<f32>);
        }
    }  // namespace

    std::vector<f32> EngineSamples()
    {
        std::vector<f32> samples(SOUND_RATE);
        Noise noise;
        f32 rumble = 0.0F;
        for (u32 at = 0; at < SOUND_RATE; ++at)
        {
            const f32 seconds = static_cast<f32>(at) / static_cast<f32>(SOUND_RATE);
            rumble += (noise.Next() - rumble) * 0.08F;
            const f32 edge = std::min(1.0F, static_cast<f32>(std::min(at, SOUND_RATE - 1 - at)) / 200.0F);

            samples[at] = 0.22F * Tone(seconds, 55.0F) + 0.14F * Tone(seconds, 110.0F) + 0.08F * Tone(seconds, 163.0F) +
                          0.55F * rumble * edge;
        }

        return samples;
    }

    std::vector<f32> CrashSamples()
    {
        std::vector<f32> samples(SOUND_RATE * 3 / 2);
        Noise noise;
        f32 body = 0.0F;
        for (u32 at = 0; at < samples.size(); ++at)
        {
            const f32 seconds = static_cast<f32>(at) / static_cast<f32>(SOUND_RATE);
            body += (noise.Next() - body) * 0.2F;
            samples[at] = std::exp(-seconds * 3.5F) * (0.8F * body + 0.2F * Tone(seconds, 48.0F));
        }

        return samples;
    }

}  // namespace rimerun
