#include "splashSound.h"

#include "splashTimeline.h"

#include <cmath>
#include <numbers>

namespace bfrost::runtime
{
    namespace
    {
        f32 Tone(f32 time, f32 hertz)
        {
            return std::sin(2.0F * std::numbers::pi_v<f32> * hertz * time);
        }

        f32 Strike(f32 since, f32 hertz, f32 decay)
        {
            if (since < 0.0F)
            {
                return 0.0F;
            }

            return Tone(since, hertz) * Progress(since, 0.0F, 0.006F) * std::exp(-decay * since);
        }

        f32 Swell(f32 time, f32 start, f32 peak, f32 end)
        {
            const f32 rise = Progress(time, start, peak);
            return rise * rise * (1.0F - Progress(time, peak, end));
        }

        f32 Landings(f32 time)
        {
            f32 sum = 0.0F;
            for (u32 piece = 0; piece < 6; ++piece)
            {
                const f32 lands = RIM_START + RIM_STEP * static_cast<f32>(piece) + 0.6F * RIM_SECONDS;
                sum += 0.07F * Strike(time - lands, 880.0F + 110.0F * static_cast<f32>(piece), 30.0F);
            }

            return sum;
        }

        f32 Sample(f32 time)
        {
            const f32 build = 0.09F * Swell(time, 0.0F, LOCK_AT - 0.1F, LOCK_AT - 0.02F) * Tone(time, 110.0F);
            const f32 lock = 0.45F * Strike(time - LOCK_AT, 65.41F, 7.0F) + 0.1F * Strike(time - LOCK_AT, 392.0F, 9.0F);
            const f32 riser = 0.08F * Swell(time, SPIKE_START[0], IMPACT_AT - 0.1F, IMPACT_AT - 0.02F) *
                              Tone(time, 220.0F + 120.0F * Progress(time, SPIKE_START[0], IMPACT_AT));
            const f32 since = time - IMPACT_AT;
            const f32 chime = 0.2F * Strike(since, 523.25F, 1.8F) + 0.13F * Strike(since, 783.99F, 2.0F) +
                              0.08F * Strike(since, 1046.5F, 2.4F) + 0.04F * Strike(since, 2093.0F, 5.0F) +
                              0.35F * Strike(since, 82.41F, 6.0F);
            const f32 name = 0.07F * Swell(time, NAME_AT, NAME_AT + 0.4F, EXIT_AT) * Tone(time, 392.0F);
            const f32 shimmer = 0.035F * Swell(time, SWEEP_AT, SWEEP_AT + 0.4F, SWEEP_AT + 1.0F) *
                                (Tone(time, 2093.0F) + Tone(time, 3135.96F));
            const f32 leave = 0.16F * Swell(time, EXIT_AT - 0.1F, EXIT_AT + 0.35F, END_AT) *
                              (Tone(time, 98.0F) + 0.5F * Tone(time, 146.83F));
            return build + Landings(time) + lock + riser + chime + name + shimmer + leave;
        }
    }  // namespace

    std::vector<f32> SplashSoundSamples()
    {
        std::vector<f32> samples(static_cast<usize>(END_AT * static_cast<f32>(SPLASH_SOUND_RATE)));
        for (usize at = 0; at < samples.size(); ++at)
        {
            const f32 time = static_cast<f32>(at) / static_cast<f32>(SPLASH_SOUND_RATE);
            samples[at] = Sample(time) * (1.0F - Progress(time, EXIT_AT, END_AT - 0.02F));
        }

        return samples;
    }

}  // namespace bfrost::runtime
