#include <doctest/doctest.h>
#include <testing/fakeAudio.h>
#include <view/gameAudio.h>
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

    TEST_CASE("TheMissileWarningStopsWhenTheJetCrashes")
    {
        FakeMixer mixer;
        FakeAudio audio{mixer};
        const rimerun::Speaker speaker{audio};
        rimerun::GameAudio sounds;
        sounds.Start(audio);
        const rimerun::Terrain land{1};
        rimerun::Flight jet{{{0.0F, -500.0F, 0.0F}, 0.0F, 0.0F}};
        rimerun::Sortie sortie;
        sortie.Missiles[0] = {.Life = 1.0F, .IsHostile = true};
        sounds.Combat.Play(speaker, sortie);
        const auto warning =
            std::ranges::find_if(mixer.Looped, [](const auto& held) { return held.second.Volume > 0.0F; });
        REQUIRE(warning != mixer.Looped.end());
        jet.Step({}, land, 1.0F / 60.0F);
        REQUIRE(jet.IsCrashed());

        sounds.Flying(speaker, jet, false);

        CHECK(warning->second.Volume == 0.0F);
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
