#include "combat/parts.h"
#include "flight/flight.h"

namespace rimerun
{
    using bfrost::f32;
    using bfrost::u32;
    using bfrost::usize;
    using bfrost::Vec3;

    namespace
    {
        constexpr std::array<usize, WAVE_COUNT> WAVE_SIZES{2, 3, 3};
        constexpr f32 ACE_HEALTH = 240.0F;
        constexpr f32 SPAWN_AHEAD = 700.0F;
        constexpr f32 SPAWN_APART = 140.0F;
        constexpr f32 SPAWN_EDGE = MAP_HALF - 300.0F;
        constexpr f32 MESSAGE_SECONDS = 2.0F;
        constexpr u32 KILL_SCORE = 100;
        constexpr u32 ACE_SCORE = 500;

        void SpawnWave(Sortie& sortie, const Aircraft& player)
        {
            const Vec3 forward = Forward(player.Attitude);
            const Vec3 ahead = glm::normalize(Vec3{forward.x, 0.0F, forward.z});
            const Vec3 across{-ahead.z, 0.0F, ahead.x};
            for (Missile& missile : sortie.Missiles)
            {
                missile.IsLost = missile.IsLost || !missile.IsHostile;
            }

            const usize size = WAVE_SIZES[sortie.Wave - 1];
            for (usize at = 0; at < size; ++at)
            {
                const f32 side = static_cast<f32>(at) - static_cast<f32>(size - 1) * 0.5F;
                Vec3 place = player.Position + ahead * SPAWN_AHEAD + across * (side * SPAWN_APART);
                place.x = std::clamp(place.x, -SPAWN_EDGE, SPAWN_EDGE);
                place.z = std::clamp(place.z, -SPAWN_EDGE, SPAWN_EDGE);
                const bool isAce = sortie.Wave == WAVE_COUNT && at == 0;
                sortie.Enemies[at] = {.Position = place,
                                      .Heading = HeadingTo(player.Position - place),
                                      .Health = isAce ? ACE_HEALTH : ENEMY_HEALTH,
                                      .GunWait = 2.0F + static_cast<f32>(at),
                                      .MissileWait = 8.0F + static_cast<f32>(at) * 4.0F,
                                      .IsAce = isAce};
            }

            Say(sortie, sortie.Wave == WAVE_COUNT ? "FINAL WAVE" : "ENEMIES AHEAD");
        }

        void StepWaves(Sortie& sortie, const Aircraft& player, f32 seconds)
        {
            if (EnemiesLeft(sortie) > 0)
            {
                return;
            }

            if (sortie.Wave == WAVE_COUNT)
            {
                sortie.Result = Outcome::Won;
                sortie.Score += static_cast<u32>(sortie.Health);
                return;
            }

            sortie.WavePause += seconds;
            if (sortie.WavePause >= WAVE_PAUSE_SECONDS)
            {
                ++sortie.Wave;
                sortie.WavePause = 0.0F;
                sortie.Rounds = FULL_ROUNDS;
                sortie.MissilesLeft = FULL_MISSILES;
                sortie.FlaresLeft = FULL_FLARES;
                SpawnWave(sortie, player);
            }
        }
    }  // namespace

    void Say(Sortie& sortie, std::string_view message)
    {
        sortie.Message = message;
        sortie.MessageSeconds = MESSAGE_SECONDS;
    }

    void Raise(Sortie& sortie, Cue cue)
    {
        sortie.Cues |= static_cast<u32>(cue);
    }

    bool Has(const Sortie& sortie, Cue cue)
    {
        return (sortie.Cues & static_cast<u32>(cue)) != 0;
    }

    void Explode(Sortie& sortie, Vec3 at, f32 size)
    {
        if (Blast* blast = FindSpare(sortie.Blasts))
        {
            *blast = {at, BLAST_SECONDS, size};
        }

        Raise(sortie, Cue::Blast);
    }

    void DamageEnemy(Sortie& sortie, usize enemy, f32 damage)
    {
        Enemy& hit = sortie.Enemies[enemy];
        if (!hit.IsAlive())
        {
            return;
        }

        hit.Health -= damage;
        if (!hit.IsAlive())
        {
            sortie.Score += hit.IsAce ? ACE_SCORE : KILL_SCORE;
            ++sortie.Downed;
            Explode(sortie, hit.Position, hit.IsAce ? 2.5F : 1.0F);
            Say(sortie, "ENEMY DOWN");
        }
    }

    void AgeBlasts(Sortie& sortie, f32 seconds)
    {
        for (Blast& blast : sortie.Blasts)
        {
            blast.Life -= seconds;
        }
    }

    void ShootDown(Sortie& sortie, Vec3 at)
    {
        sortie.Blasts.front() = {at, BLAST_SECONDS * 2.0F, 2.5F};
    }

    void DamagePlayer(Sortie& sortie, f32 damage)
    {
        if (sortie.Result != Outcome::Flying)
        {
            return;
        }

        sortie.Health = std::max(sortie.Health - damage, 0.0F);
        Raise(sortie, Cue::Damage);
        Say(sortie, "HIT");
        if (sortie.Health <= 0.0F)
        {
            sortie.Result = Outcome::Lost;
        }
    }

    u32 EnemiesLeft(const Sortie& sortie)
    {
        return static_cast<u32>(std::ranges::count_if(sortie.Enemies, &Enemy::IsAlive));
    }

    void StartSortie(Sortie& sortie, const Aircraft& player)
    {
        sortie = {};
        SpawnWave(sortie, player);
    }

    void StepSortie(Sortie& sortie, const Aircraft& player, const Triggers& triggers, const Terrain& terrain,
                    f32 seconds)
    {
        sortie.Cues = 0;
        if (sortie.Result != Outcome::Flying)
        {
            return;
        }

        sortie.MessageSeconds = std::max(sortie.MessageSeconds - seconds, 0.0F);
        AgeBlasts(sortie, seconds);
        StepEnemies(sortie, player, terrain, seconds);
        StepWeapons(sortie, player, triggers, terrain, seconds);
        StepProjectiles(sortie, player, terrain, seconds);
        if (sortie.Result == Outcome::Flying)
        {
            StepWaves(sortie, player, seconds);
        }
    }

}  // namespace rimerun
