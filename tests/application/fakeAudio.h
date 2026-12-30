#pragma once

#include <audio/audio.h>

#include <map>
#include <vector>

struct FakeMixer
{
    struct Held
    {
        bfrost::f32 Volume = 0.0F;
        bfrost::f32 Pitch = 0.0F;
    };

    bfrost::u32 Sounds = 0;
    bfrost::u32 Updates = 0;
    std::vector<bfrost::u32> Played;
    std::vector<std::vector<bfrost::f32>> Samples;
    std::vector<bfrost::u32> Rates;
    std::map<bfrost::u32, Held> Looped;
};

class FakeAudio final : public bfrost::audio::Audio
{
public:
    explicit FakeAudio(FakeMixer& mixer) : Mixer(mixer) {}

    bfrost::u32 Add(std::span<const bfrost::f32> samples, bfrost::u32 rate) override
    {
        Mixer.Samples.emplace_back(samples.begin(), samples.end());
        Mixer.Rates.push_back(rate);
        return ++Mixer.Sounds;
    }

    void Play(bfrost::u32 sound) override
    {
        Mixer.Played.push_back(sound);
    }

    void Loop(bfrost::u32 sound, bfrost::f32 volume, bfrost::f32 pitch) override
    {
        Mixer.Looped[sound] = {volume, pitch};
    }

    void Update() override
    {
        ++Mixer.Updates;
    }

private:
    FakeMixer& Mixer;
};
