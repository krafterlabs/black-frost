#pragma once

#include "flight/terrain.h"

#include <math/types/types.h>

#include <array>
#include <string_view>

namespace rimerun
{

    constexpr bfrost::usize ENEMY_COUNT = 3;
    constexpr bfrost::usize SHOT_COUNT = 64;
    constexpr bfrost::usize MISSILE_COUNT = 12;
    constexpr bfrost::usize FLARE_COUNT = 4;
    constexpr bfrost::usize BLAST_COUNT = 8;
    constexpr bfrost::u32 WAVE_COUNT = 3;

    constexpr bfrost::f32 FULL_HEALTH = 100.0F;
    constexpr bfrost::f32 ENEMY_HEALTH = 60.0F;
    constexpr bfrost::u32 FULL_ROUNDS = 500;
    constexpr bfrost::u32 FULL_MISSILES = 6;
    constexpr bfrost::u32 FULL_FLARES = 8;
    constexpr bfrost::f32 LOCK_SECONDS = 1.2F;
    constexpr bfrost::f32 WAVE_PAUSE_SECONDS = 3.0F;
    constexpr bfrost::f32 BLAST_SECONDS = 0.7F;

    enum class Cue : bfrost::u32
    {
        Gun = 1,
        Launch = 2,
        Blast = 4,
        Damage = 8,
        Lock = 16
    };

    enum class Outcome : bfrost::u8
    {
        Flying,
        Won,
        Lost
    };

    struct Aircraft
    {
    public:
        bfrost::Vec3 Position{0.0F};
        bfrost::Quat Attitude{1.0F, 0.0F, 0.0F, 0.0F};
        bfrost::f32 Speed = 0.0F;
        bool IsDodging = false;
    };

    struct Triggers
    {
    public:
        bool IsFiring = false;
        bool IsLaunching = false;
        bool IsFlaring = false;
        bool IsSwitching = false;
    };

    struct Enemy
    {
    public:
        bfrost::Vec3 Position{0.0F};
        bfrost::f32 Heading = 0.0F;
        bfrost::f32 Pitch = 0.0F;
        bfrost::f32 Health = 0.0F;
        bfrost::f32 GunWait = 2.0F;
        bfrost::f32 MissileWait = 8.0F;
        bfrost::f32 Breaking = 0.0F;
        bool IsAce = false;

        bool IsAlive() const
        {
            return Health > 0.0F;
        }

        bfrost::Quat Attitude() const;
    };

    struct Shot
    {
    public:
        bfrost::Vec3 Position{0.0F};
        bfrost::Vec3 Velocity{0.0F};
        bfrost::f32 Life = 0.0F;
        bool IsHostile = false;
    };

    struct Missile
    {
    public:
        bfrost::Vec3 Position{0.0F};
        bfrost::Vec3 Velocity{0.0F};
        bfrost::f32 Life = 0.0F;
        bfrost::usize Target = 0;
        bool IsHostile = false;
        bool IsDecoyed = false;
        bool IsLost = false;
    };

    struct Flare
    {
    public:
        bfrost::Vec3 Position{0.0F};
        bfrost::f32 Life = 0.0F;
    };

    struct Blast
    {
    public:
        bfrost::Vec3 Position{0.0F};
        bfrost::f32 Life = 0.0F;
        bfrost::f32 Size = 1.0F;
    };

    struct Sortie
    {
    public:
        std::array<Enemy, ENEMY_COUNT> Enemies{};
        std::array<Shot, SHOT_COUNT> Shots{};
        std::array<Missile, MISSILE_COUNT> Missiles{};
        std::array<Flare, FLARE_COUNT> Flares{};
        std::array<Blast, BLAST_COUNT> Blasts{};
        std::string_view Message;
        bfrost::f32 MessageSeconds = 0.0F;
        bfrost::f32 Health = FULL_HEALTH;
        bfrost::f32 GunCooldown = 0.0F;
        bfrost::f32 LockedFor = 0.0F;
        bfrost::f32 WavePause = 0.0F;
        bfrost::usize LockTarget = 0;
        bfrost::u32 Rounds = FULL_ROUNDS;
        bfrost::u32 MissilesLeft = FULL_MISSILES;
        bfrost::u32 FlaresLeft = FULL_FLARES;
        bfrost::u32 Score = 0;
        bfrost::u32 Downed = 0;
        bfrost::u32 Wave = 1;
        bfrost::u32 Cues = 0;
        Outcome Result = Outcome::Flying;
    };

    void StartSortie(Sortie& sortie, const Aircraft& player);
    void StepSortie(Sortie& sortie, const Aircraft& player, const Triggers& triggers, const Terrain& terrain,
                    bfrost::f32 seconds);
    void AgeBlasts(Sortie& sortie, bfrost::f32 seconds);
    void ShootDown(Sortie& sortie, bfrost::Vec3 at);
    void DamagePlayer(Sortie& sortie, bfrost::f32 damage);
    void LaunchHostile(Sortie& sortie, bfrost::Vec3 from, const Aircraft& player);
    bfrost::u32 EnemiesLeft(const Sortie& sortie);
    bool IsLocked(const Sortie& sortie);
    bool IsUnderAttack(const Sortie& sortie);
    bool HasSight(const Terrain& terrain, bfrost::Vec3 from, bfrost::Vec3 to);
    bool Has(const Sortie& sortie, Cue cue);

}  // namespace rimerun
