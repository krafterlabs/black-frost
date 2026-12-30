#include "view/gameAudio.h"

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
        speaker.Loop(Engine, 0.0F, 1.0F);
        speaker.Loop(Wind, 0.15F, 0.7F);
        speaker.Loop(MenuMusic, 0.6F, 1.0F);
        speaker.Loop(FlightMusic, 0.0F, 1.0F);
    }

    void GameAudio::Flying(const Speaker& speaker, const Flight& jet, bool isStopped)
    {
        const bool isSilent = isStopped || jet.IsCrashed();
        const f32 pace = jet.Speed() / CRUISE_SPEED;
        speaker.Loop(Engine, isSilent ? 0.0F : (jet.IsBoosting() ? 0.9F : 0.5F), pace);
        speaker.Loop(Wind, isSilent ? 0.0F : 0.25F * pace, pace);
        speaker.Loop(FlightMusic, isStopped ? 0.0F : 0.35F, 1.0F);
        speaker.Loop(MenuMusic, 0.0F, 1.0F);
        if (isStopped)
        {
            Combat.Silence(speaker);
        }
    }

}  // namespace rimerun
