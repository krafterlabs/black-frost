#include "view/combatAudio.h"

#include "view/combatSounds.h"

namespace rimerun
{
    namespace
    {
        constexpr std::array<Cue, 5> CUES{Cue::Gun, Cue::Launch, Cue::Blast, Cue::Damage, Cue::Lock};
    }  // namespace

    void CombatAudio::Start(bfrost::audio::Audio& audio)
    {
        Sounds = {audio.Add(GunSamples(), SOUND_RATE), audio.Add(MissileSamples(), SOUND_RATE),
                  audio.Add(ExplosionSamples(), SOUND_RATE), audio.Add(DamageSamples(), SOUND_RATE),
                  audio.Add(LockSamples(), SOUND_RATE)};
        Warning = audio.Add(WarningSamples(), SOUND_RATE);
    }

    void CombatAudio::Play(const Speaker& speaker, const Sortie& sortie)
    {
        for (bfrost::usize at = 0; at < CUES.size(); ++at)
        {
            if (Has(sortie, CUES[at]))
            {
                speaker.Play(Sounds[at]);
            }
        }

        speaker.Loop(Warning, IsUnderAttack(sortie) ? 0.8F : 0.0F, 1.0F);
    }

    void CombatAudio::Silence(const Speaker& speaker)
    {
        speaker.Loop(Warning, 0.0F, 1.0F);
    }

}  // namespace rimerun
