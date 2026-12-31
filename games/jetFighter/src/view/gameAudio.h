#pragma once

#include "flight/flight.h"
#include "view/combatAudio.h"
#include "view/speaker.h"

#include <engine.h>

namespace rimerun
{

    enum class Chime : bfrost::u8
    {
        Move,
        Confirm,
        Count,
        Go,
        Gate,
        Finish,
        Lose
    };

    struct Alerts
    {
    public:
        bool IsGroundClose = false;
        bool IsHullLow = false;
        bool IsLocked = false;
        bfrost::f32 Tracking = 0.0F;
    };

    class GameAudio
    {
    public:
        void Start(bfrost::audio::Audio& audio);
        void Play(const Speaker& speaker, Chime chime) const;
        void Crashed(const Speaker& speaker) const;
        void Menu(const Speaker& speaker);
        void Flying(const Speaker& speaker, const Flight& jet, bool isStopped, const Alerts& alerts = {});

        CombatAudio Combat;

    private:
        std::array<bfrost::u32, 7> Chimes{};
        bfrost::u32 Engine = 0;
        bfrost::u32 Crash = 0;
        bfrost::u32 Wind = 0;
        bfrost::u32 MenuMusic = 0;
        bfrost::u32 FlightMusic = 0;
        bfrost::u32 PullUp = 0;
        bfrost::u32 LowHull = 0;
        bfrost::u32 Tracking = 0;
        bfrost::u32 Locked = 0;
    };

}  // namespace rimerun
