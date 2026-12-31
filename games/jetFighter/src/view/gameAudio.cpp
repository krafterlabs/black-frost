#include "view/gameAudio.h"

#include "view/combatSounds.h"
#include "view/uiSounds.h"

namespace rimerun
{
    using bfrost::f32;

    void GameAudio::Start(bfrost::audio::Audio& audio)
    {
        Engine = audio.Add(EngineSamples(), SOUND_RATE);
        Crash = audio.Add(CrashSamples(), SOUND_RATE);
        Combat.Start(audio);
        Chimes = {audio.Add(MoveSamples(), SOUND_RATE),  audio.Add(ConfirmSamples(), SOUND_RATE),
                  audio.Add(CountSamples(), SOUND_RATE), audio.Add(GoSamples(), SOUND_RATE),
                  audio.Add(GateSamples(), SOUND_RATE),  audio.Add(FinishSamples(), SOUND_RATE),
                  audio.Add(LoseSamples(), SOUND_RATE)};
        Wind = audio.Add(WindSamples(), SOUND_RATE);
        MenuMusic = audio.Add(MenuMusicSamples(), SOUND_RATE);
        FlightMusic = audio.Add(FlightMusicSamples(), SOUND_RATE);
        PullUp = audio.Add(PullUpSamples(), SOUND_RATE);
        LowHull = audio.Add(HullSamples(), SOUND_RATE);
        Tracking = audio.Add(TrackingSamples(), SOUND_RATE);
        Locked = audio.Add(LockedSamples(), SOUND_RATE);
    }

    void GameAudio::Play(const Speaker& speaker, Chime chime) const
    {
        speaker.Play(Chimes[static_cast<bfrost::usize>(chime)]);
    }

    void GameAudio::Crashed(const Speaker& speaker) const
    {
        speaker.Play(Crash);
    }

    void GameAudio::Menu(const Speaker& speaker)
    {
        Combat.Silence(speaker);
        for (const bfrost::u32 alarm : {PullUp, LowHull, Tracking, Locked})
        {
            speaker.Loop(alarm, 0.0F, 1.0F);
        }

        speaker.Loop(Engine, 0.0F, 1.0F);
        speaker.Loop(Wind, 0.15F, 0.7F);
        speaker.Loop(MenuMusic, 0.6F, 1.0F);
        speaker.Loop(FlightMusic, 0.0F, 1.0F);
    }

    void GameAudio::Flying(const Speaker& speaker, const Flight& jet, bool isStopped, const Alerts& alerts)
    {
        const bool isSilent = isStopped || jet.IsCrashed();
        const f32 pace = jet.Speed() / CRUISE_SPEED;
        const f32 thrust = jet.IsBoosting() ? 0.9F : 0.35F + 0.3F * jet.Throttle();
        const f32 rush = jet.IsBraking() || jet.Doing() != Manoeuvre::None ? 0.45F : 0.25F;
        speaker.Loop(Engine, isSilent ? 0.0F : thrust, pace);
        speaker.Loop(Wind, isSilent ? 0.0F : rush * pace, pace);
        speaker.Loop(PullUp, !isSilent && alerts.IsGroundClose ? 0.9F : 0.0F, 1.0F);
        speaker.Loop(LowHull, !isSilent && alerts.IsHullLow ? 0.6F : 0.0F, 1.0F);
        speaker.Loop(Tracking, !isSilent && !alerts.IsLocked && alerts.Tracking > 0.0F ? 0.6F : 0.0F,
                     1.0F + alerts.Tracking);
        speaker.Loop(Locked, !isSilent && alerts.IsLocked ? 0.5F : 0.0F, 1.0F);
        speaker.Loop(FlightMusic, isStopped ? 0.0F : 0.35F, 1.0F);
        speaker.Loop(MenuMusic, 0.0F, 1.0F);
        if (isStopped)
        {
            Combat.Silence(speaker);
        }
    }

}  // namespace rimerun
