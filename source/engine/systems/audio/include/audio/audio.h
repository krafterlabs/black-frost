#pragma once

#include <base/types.h>

#include <memory>
#include <span>

namespace bfrost::audio
{

    class Audio
    {
    public:
        Audio() = default;
        virtual ~Audio() = default;

        Audio(Audio&&) = delete;

        static std::unique_ptr<Audio> Create(f32 volume);

        virtual u32 Add(std::span<const f32> samples, u32 rate) = 0;
        virtual u32 AddWave(std::span<const unsigned char> wave) = 0;
        virtual void Play(u32 sound) = 0;
        virtual void Loop(u32 sound, f32 volume, f32 pitch) = 0;
        virtual void Update() = 0;

        virtual void SetVolume(f32) {}
    };

}  // namespace bfrost::audio
