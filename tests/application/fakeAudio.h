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
    bfrost::f32 Volume = 1.0F;
    std::vector<bfrost::u32> Played;
    std::map<bfrost::u32, Held> Looped;
};

class FakeAudio final : public bfrost::audio::Audio
{
public:
    explicit FakeAudio(FakeMixer& mixer) : Mixer(mixer) {}

    bfrost::u32 Add(std::span<const bfrost::f32>, bfrost::u32) override
    {
        return ++Mixer.Sounds;
    }

    bfrost::u32 AddWave(std::span<const unsigned char>) override
    {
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

    void SetVolume(bfrost::f32 volume) override
    {
        Mixer.Volume = volume;
    }

private:
    FakeMixer& Mixer;
};
