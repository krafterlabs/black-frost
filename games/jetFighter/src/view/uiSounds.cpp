#include "view/uiSounds.h"

#include "view/render.h"

#include <array>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::usize;

    namespace
    {
        constexpr std::array<f32, 4> FANFARE{523.25F, 659.25F, 783.99F, 1046.5F};
        constexpr std::array<f32, 4> FALLING{392.0F, 329.63F, 261.63F, 196.0F};
        constexpr std::array<f32, 4> PAD_ROOTS{110.0F, 87.31F, 130.81F, 98.0F};
        constexpr std::array<f32, 8> PULSE{55.0F, 55.0F, 65.41F, 55.0F, 73.42F, 55.0F, 65.41F, 49.0F};
        constexpr f32 CHORD_SECONDS = 2.0F;
        constexpr f32 BEAT_SECONDS = 0.25F;

        f32 Blip(f32 seconds, f32 hertz, f32 decay)
        {
            return std::exp(-seconds * decay) * std::min(seconds * 200.0F, 1.0F) * Tone(seconds, hertz);
        }

        std::vector<f32> Notes(const std::array<f32, 4>& notes, f32 apart, f32 length)
        {
            return Render(length,
                          [&notes, apart](f32 seconds, f32)
                          {
                              const usize at = std::min(static_cast<usize>(seconds / apart), notes.size() - 1);
                              const f32 since = seconds - static_cast<f32>(at) * apart;
                              return 0.4F * Blip(since, notes[at], 3.0F) + 0.15F * Blip(since, notes[at] * 2.0F, 6.0F);
                          });
        }
    }  // namespace

    std::vector<f32> MoveSamples()
    {
        return Render(0.08F, [](f32 seconds, f32) { return 0.3F * Blip(seconds, 620.0F, 40.0F); });
    }

    std::vector<f32> ConfirmSamples()
    {
        return Render(0.25F,
                      [](f32 seconds, f32) { return 0.35F * Blip(seconds, seconds < 0.08F ? 660.0F : 990.0F, 10.0F); });
    }

    std::vector<f32> CountSamples()
    {
        return Render(0.3F, [](f32 seconds, f32) { return 0.45F * Blip(seconds, 440.0F, 12.0F); });
    }

    std::vector<f32> GoSamples()
    {
        return Render(0.7F, [](f32 seconds, f32)
                      { return 0.35F * Blip(seconds, 880.0F, 4.0F) + 0.2F * Blip(seconds, 1320.0F, 4.0F); });
    }

    std::vector<f32> GateSamples()
    {
        return Render(0.6F, [](f32 seconds, f32)
                      { return 0.3F * Blip(seconds, 1046.5F, 7.0F) + 0.25F * Blip(seconds, 1568.0F, 5.0F); });
    }

    std::vector<f32> FinishSamples()
    {
        return Notes(FANFARE, 0.16F, 1.8F);
    }

    std::vector<f32> LoseSamples()
    {
        return Notes(FALLING, 0.28F, 2.0F);
    }

    std::vector<f32> WindSamples()
    {
        return Render(2.0F,
                      [](f32 seconds, f32 body)
                      {
                          return body * (0.5F + 0.2F * Tone(seconds, 0.5F)) *
                                 std::min({seconds * 20.0F, (2.0F - seconds) * 20.0F, 1.0F});
                      });
    }

    std::vector<f32> MenuMusicSamples()
    {
        return Render(CHORD_SECONDS * static_cast<f32>(PAD_ROOTS.size()),
                      [](f32 seconds, f32)
                      {
                          const usize chord = static_cast<usize>(seconds / CHORD_SECONDS) % PAD_ROOTS.size();
                          const f32 since = std::fmod(seconds, CHORD_SECONDS);
                          const f32 root = PAD_ROOTS[chord];
                          const f32 swell = std::min({since * 2.0F, (CHORD_SECONDS - since) * 2.0F, 1.0F});
                          return swell * (0.2F * Tone(seconds, root) + 0.14F * Tone(seconds, root * 1.5F) +
                                          0.1F * Tone(seconds, root * 2.0F) + 0.07F * Tone(seconds, root * 3.0F));
                      });
    }

    std::vector<f32> FlightMusicSamples()
    {
        return Render(BEAT_SECONDS * 32.0F,
                      [](f32 seconds, f32 body)
                      {
                          const usize beat = static_cast<usize>(seconds / BEAT_SECONDS);
                          const f32 since = std::fmod(seconds, BEAT_SECONDS);
                          const f32 bass = PULSE[beat % PULSE.size()];
                          const f32 kick = beat % 2 == 0 ? Blip(since, 52.0F, 22.0F) : 0.0F;
                          const f32 hat = beat % 2 == 1 ? body * std::exp(-since * 60.0F) : 0.0F;
                          return 0.3F * Blip(since, bass * 2.0F, 9.0F) + 0.4F * kick + 0.25F * hat;
                      });
    }

}  // namespace rimerun
