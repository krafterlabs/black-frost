#include "view/combatSounds.h"

#include "view/render.h"

namespace rimerun
{
    using bfrost::f32;

    std::vector<f32> GunSamples()
    {
        return Render(0.09F, [](f32 seconds, f32 body)
                      { return std::exp(-seconds * 45.0F) * (body + 0.4F * Tone(seconds, 130.0F)); });
    }

    std::vector<f32> MissileSamples()
    {
        return Render(1.2F, [](f32 seconds, f32 body)
                      { return std::min(seconds * 12.0F, 1.0F) * std::exp(-seconds * 2.2F) * body * 1.2F; });
    }

    std::vector<f32> ExplosionSamples()
    {
        return Render(1.6F, [](f32 seconds, f32 body)
                      { return std::exp(-seconds * 2.8F) * (body + 0.5F * Tone(seconds, 38.0F)); });
    }

    std::vector<f32> DamageSamples()
    {
        return Render(0.25F, [](f32 seconds, f32 body)
                      { return std::exp(-seconds * 14.0F) * (0.6F * body + 0.5F * Tone(seconds, 90.0F)); });
    }

    std::vector<f32> LockSamples()
    {
        return Render(0.4F, [](f32 seconds, f32) { return 0.3F * Tone(seconds, seconds < 0.2F ? 880.0F : 1320.0F); });
    }

    std::vector<f32> WarningSamples()
    {
        return Render(0.5F, [](f32 seconds, f32) { return seconds < 0.25F ? 0.35F * Tone(seconds, 980.0F) : 0.0F; });
    }

    std::vector<f32> PullUpSamples()
    {
        return Render(0.6F, [](f32 seconds, f32)
                      { return seconds < 0.4F ? 0.4F * Tone(seconds, seconds < 0.2F ? 520.0F : 390.0F) : 0.0F; });
    }

    std::vector<f32> HullSamples()
    {
        return Render(1.2F, [](f32 seconds, f32) { return seconds < 0.15F ? 0.3F * Tone(seconds, 440.0F) : 0.0F; });
    }

    std::vector<f32> TrackingSamples()
    {
        return Render(0.25F, [](f32 seconds, f32) { return seconds < 0.07F ? 0.25F * Tone(seconds, 760.0F) : 0.0F; });
    }

    std::vector<f32> LockedSamples()
    {
        return Render(0.5F, [](f32 seconds, f32) { return 0.18F * Tone(seconds, 1180.0F); });
    }

}  // namespace rimerun
