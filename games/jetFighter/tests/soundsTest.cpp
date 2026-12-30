#include <doctest/doctest.h>
#include <view/sounds.h>

#include <algorithm>
#include <cmath>
#include <span>

namespace
{
    using bfrost::f32;

    f32 Loudest(std::span<const f32> samples)
    {
        f32 loudest = 0.0F;
        for (const f32 sample : samples)
        {
            loudest = std::max(loudest, std::abs(sample));
        }

        return loudest;
    }

    TEST_CASE("EngineSoundIsAudibleAndInsideTheRange")
    {
        const std::vector<f32> samples = rimerun::EngineSamples();

        const f32 loudest = Loudest(samples);

        CHECK(samples.size() == rimerun::SOUND_RATE);
        CHECK(loudest > 0.2F);
        CHECK(loudest <= 1.0F);
    }

    TEST_CASE("EngineSoundLoopsWithoutAClick")
    {
        const std::vector<f32> samples = rimerun::EngineSamples();

        const f32 step = std::abs(samples.front() - samples.back());

        CHECK(step < 0.1F);
    }

    TEST_CASE("CrashSoundStartsLoudAndDiesAway")
    {
        const std::vector<f32> samples = rimerun::CrashSamples();
        const std::span<const f32> all{samples};

        const f32 start = Loudest(all.first(all.size() / 4));

        CHECK(start > 0.4F);
        CHECK(start <= 1.0F);
        CHECK(Loudest(all.last(all.size() / 20)) < 0.05F);
    }
}  // namespace
