#include "combat/parts.h"
#include "flight/flight.h"

namespace rimerun
{
    using bfrost::f32;
    using bfrost::usize;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 GUN_PERIOD = 0.08F;
        constexpr f32 SHOT_SPEED = 750.0F;
        constexpr f32 SHOT_LIFE = 1.0F;
        constexpr f32 AIM_CONE = 0.07F;
        constexpr f32 ENEMY_SPEED = 75.0F;
        constexpr f32 LOCK_CONE = 0.35F;
        constexpr f32 LOCK_RANGE = 900.0F;
        constexpr f32 MISSILE_SPEED = 260.0F;
        constexpr f32 MISSILE_LIFE = 8.0F;
        constexpr f32 FLARE_LIFE = 3.0F;
        constexpr f32 FLARE_REACH = 700.0F;

        bool IsInReach(const Enemy& enemy, const Aircraft& player, f32 cone)
        {
            const Vec3 to = enemy.Position - player.Position;
            return enemy.IsAlive() && glm::length(to) < LOCK_RANGE && AngleBetween(Forward(player.Attitude), to) < cone;
        }

        void Shoot(Sortie& sortie, const Aircraft& player)
        {
            Vec3 aim = Forward(player.Attitude);
            for (const Enemy& enemy : sortie.Enemies)
            {
                if (IsInReach(enemy, player, AIM_CONE))
                {
                    const Vec3 to = enemy.Position - player.Position;
                    const Vec3 lead = Forward(enemy.Attitude()) * ENEMY_SPEED * (glm::length(to) / SHOT_SPEED);
                    aim = glm::normalize(to + lead);
                    break;
                }
            }

            Fire(sortie, {player.Position + aim * 8.0F, aim * SHOT_SPEED, SHOT_LIFE, false});
            sortie.GunCooldown = GUN_PERIOD;
            --sortie.Rounds;
            Raise(sortie, Cue::Gun);
        }

        void Track(Sortie& sortie, const Aircraft& player, f32 seconds)
        {
            const bool wasLocked = IsLocked(sortie);
            if (IsInReach(sortie.Enemies[sortie.LockTarget], player, LOCK_CONE))
            {
                sortie.LockedFor += seconds;
            }
            else
            {
                sortie.LockedFor = 0.0F;
                for (usize at = 0; at < ENEMY_COUNT; ++at)
                {
                    if (IsInReach(sortie.Enemies[at], player, LOCK_CONE))
                    {
                        sortie.LockTarget = at;
                        break;
                    }
                }
            }

            if (!wasLocked && IsLocked(sortie))
            {
                Raise(sortie, Cue::Lock);
                Say(sortie, "LOCKED");
            }
        }

        void Launch(Sortie& sortie, const Aircraft& player)
        {
            Missile* missile = FindSpare(sortie.Missiles);
            if (!IsLocked(sortie) || sortie.MissilesLeft == 0 || missile == nullptr)
            {
                Say(sortie, sortie.MissilesLeft == 0 ? "NO MISSILES" : "NO LOCK");
                return;
            }

            *missile = {.Position = player.Position,
                        .Velocity = Forward(player.Attitude) * MISSILE_SPEED,
                        .Life = MISSILE_LIFE,
                        .Target = sortie.LockTarget};
            --sortie.MissilesLeft;
            Raise(sortie, Cue::Launch);
        }

        void DropFlare(Sortie& sortie, const Aircraft& player)
        {
            Flare* flare = FindSpare(sortie.Flares);
            if (sortie.FlaresLeft == 0 || flare == nullptr)
            {
                return;
            }

            *flare = {player.Position - Forward(player.Attitude) * 15.0F, FLARE_LIFE};
            --sortie.FlaresLeft;
            const usize dropped = static_cast<usize>(flare - sortie.Flares.data());
            for (Missile& missile : sortie.Missiles)
            {
                if (missile.IsHostile && glm::length(missile.Position - player.Position) < FLARE_REACH)
                {
                    missile.IsDecoyed = true;
                    missile.Target = dropped;
                }
            }
        }
    }  // namespace

    bool IsLocked(const Sortie& sortie)
    {
        return sortie.LockedFor >= LOCK_SECONDS && sortie.Enemies[sortie.LockTarget].IsAlive();
    }

    void Fire(Sortie& sortie, const Shot& shot)
    {
        if (Shot* spare = FindSpare(sortie.Shots))
        {
            *spare = shot;
        }
    }

    void LaunchHostile(Sortie& sortie, Vec3 from, const Aircraft& player)
    {
        if (Missile* missile = FindSpare(sortie.Missiles))
        {
            *missile = {.Position = from,
                        .Velocity = glm::normalize(player.Position - from) * MISSILE_SPEED * 0.75F,
                        .Life = MISSILE_LIFE,
                        .IsHostile = true};
            Say(sortie, "MISSILE! PRESS F");
        }
    }

    void StepWeapons(Sortie& sortie, const Aircraft& player, const Triggers& triggers, f32 seconds)
    {
        sortie.GunCooldown -= seconds;
        if (triggers.IsFiring && sortie.GunCooldown <= 0.0F && sortie.Rounds > 0)
        {
            Shoot(sortie, player);
        }

        Track(sortie, player, seconds);
        if (triggers.IsLaunching)
        {
            Launch(sortie, player);
        }

        if (triggers.IsFlaring)
        {
            DropFlare(sortie, player);
        }
    }

}  // namespace rimerun
