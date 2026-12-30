#pragma once

#include <engine.h>

namespace rimerun
{

    struct Speaker
    {
    public:
        bfrost::audio::Audio& Out;
        bool IsMuted = false;

        void Play(bfrost::u32 sound) const
        {
            if (!IsMuted)
            {
                Out.Play(sound);
            }
        }

        void Loop(bfrost::u32 sound, bfrost::f32 volume, bfrost::f32 pitch) const
        {
            Out.Loop(sound, IsMuted ? 0.0F : volume, pitch);
        }
    };

}  // namespace rimerun
