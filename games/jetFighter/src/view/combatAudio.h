#pragma once

#include "combat/sortie.h"
#include "view/speaker.h"

#include <engine.h>

#include <array>

namespace rimerun
{

    class CombatAudio
    {
    public:
        void Start(bfrost::audio::Audio& audio);
        void Play(const Speaker& speaker, const Sortie& sortie);
        void Silence(const Speaker& speaker);

    private:
        std::array<bfrost::u32, 5> Sounds{};
        bfrost::u32 Warning = 0;
    };

}  // namespace rimerun
