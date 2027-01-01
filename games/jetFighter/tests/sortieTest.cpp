#include "combat/sortie.h"

#include <doctest/doctest.h>

#include <algorithm>

namespace
{
    using bfrost::f32;
    using bfrost::Vec3;
    using rimerun::Aircraft;
    using rimerun::Cue;
    using rimerun::Enemy;
    using rimerun::Outcome;
    using rimerun::Sortie;
    using rimerun::Terrain;
    using rimerun::Triggers;

    constexpr f32 STEP = 1.0F / 60.0F;
    const Aircraft PLAYER{{0.0F, 1500.0F, 0.0F}, bfrost::Quat{1.0F, 0.0F, 0.0F, 0.0F}};

    Sortie WithEnemyAt(Vec3 offset)
    {
        Sortie sortie;
        rimerun::StartSortie(sortie, PLAYER);
        sortie.Enemies = {};
        sortie.Enemies[0] = {.Position = PLAYER.Position + offset, .Health = rimerun::ENEMY_HEALTH};
        sortie.Enemies[0].MissileWait = 1000.0F;
        sortie.Enemies[0].GunWait = 1000.0F;
        return sortie;
    }

    void Run(Sortie& sortie, const Triggers& triggers, f32 seconds)
    {
        const Terrain terrain{1};
        for (int frame = 0; frame < static_cast<int>(seconds / STEP); ++frame)
        {
            rimerun::StepSortie(sortie, PLAYER, triggers, terrain, STEP);
        }
    }

    TEST_CASE("SortieStartsAFullFirstWave")
    {
        Sortie sortie;

        rimerun::StartSortie(sortie, PLAYER);

        CHECK(sortie.Wave == 1);
        CHECK(rimerun::EnemiesLeft(sortie) == 2);
        CHECK(sortie.Health == rimerun::FULL_HEALTH);
        CHECK(sortie.Rounds == rimerun::FULL_ROUNDS);
        CHECK(sortie.Result == Outcome::Flying);
    }

    TEST_CASE("SortieCountsTheEnemiesShotDown")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, -200.0F});

        Run(sortie, {.IsFiring = true}, 3.0F);

        CHECK(sortie.Downed == 1);
    }

    TEST_CASE("SortieGunHitsTheEnemyAhead")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, -200.0F});

        Run(sortie, {.IsFiring = true}, 0.5F);

        CHECK(sortie.Enemies[0].Health < rimerun::ENEMY_HEALTH);
        CHECK(sortie.Rounds < rimerun::FULL_ROUNDS);
    }

    TEST_CASE("SortieAMissileInFlightDoesNotTurnOntoTheNextWave")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, -200.0F});
        sortie.Enemies[0].Health = 0.0F;
        sortie.Missiles[0] = {.Position = PLAYER.Position, .Velocity = {0.0F, 0.0F, -260.0F}, .Life = 8.0F};
        sortie.WavePause = rimerun::WAVE_PAUSE_SECONDS;

        Run(sortie, {}, STEP * 2.0F);

        CHECK(sortie.Wave == 2);
        CHECK(sortie.Missiles[0].IsLost);
    }

    TEST_CASE("SortieGunMissesTheEnemyBehind")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, 400.0F});

        Run(sortie, {.IsFiring = true}, 0.5F);

        CHECK(sortie.Enemies[0].Health == rimerun::ENEMY_HEALTH);
    }

    TEST_CASE("SortieEmptyGunDoesNotFire")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, -200.0F});
        sortie.Rounds = 0;

        Run(sortie, {.IsFiring = true}, 0.5F);

        CHECK(sortie.Enemies[0].Health == rimerun::ENEMY_HEALTH);
        CHECK(sortie.Rounds == 0);
    }

    TEST_CASE("SortieMissileNeedsALock")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, -500.0F});

        Run(sortie, {.IsLaunching = true}, STEP * 1.5F);

        CHECK(sortie.MissilesLeft == rimerun::FULL_MISSILES);
    }

    TEST_CASE("SortieLockedMissileDestroysTheEnemyAndScores")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, -500.0F});
        Run(sortie, {}, rimerun::LOCK_SECONDS + 0.2F);
        const bool wasLocked = rimerun::IsLocked(sortie);

        Run(sortie, {.IsLaunching = true}, STEP * 1.5F);
        const bool hasLaunched = sortie.MissilesLeft == rimerun::FULL_MISSILES - 1;
        Run(sortie, {}, 2.5F);

        CHECK(wasLocked);
        CHECK(hasLaunched);
        CHECK(sortie.Score >= 100);
    }

    TEST_CASE("SortieEnemyBehindIsNeverLocked")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, 500.0F});

        Run(sortie, {}, rimerun::LOCK_SECONDS + 0.2F);

        CHECK_FALSE(rimerun::IsLocked(sortie));
    }

    TEST_CASE("SortieEnemyMissileHurtsThePlayer")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, 3000.0F});
        rimerun::LaunchHostile(sortie, PLAYER.Position + Vec3{0.0F, 0.0F, 300.0F}, PLAYER);

        Run(sortie, {}, 3.0F);

        CHECK(sortie.Health < rimerun::FULL_HEALTH);
    }

    TEST_CASE("SortieFlareDrawsTheMissileAway")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, 3000.0F});
        rimerun::LaunchHostile(sortie, PLAYER.Position + Vec3{0.0F, 0.0F, 300.0F}, PLAYER);

        Run(sortie, {.IsFlaring = true}, STEP * 1.5F);
        Run(sortie, {}, 6.0F);

        CHECK(sortie.Health == rimerun::FULL_HEALTH);
        CHECK(sortie.FlaresLeft == rimerun::FULL_FLARES - 1);
    }

    TEST_CASE("SortieFlareWorksAtTheFarthestEnemyLaunch")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, 3000.0F});
        rimerun::LaunchHostile(sortie, PLAYER.Position + Vec3{0.0F, 0.0F, 890.0F}, PLAYER);

        Run(sortie, {.IsFlaring = true}, STEP * 1.5F);
        Run(sortie, {}, 8.0F);

        CHECK(sortie.Health == rimerun::FULL_HEALTH);
    }

    TEST_CASE("SortieClearingAWaveStartsTheNext")
    {
        Sortie sortie;
        rimerun::StartSortie(sortie, PLAYER);
        sortie.Enemies = {};

        Run(sortie, {}, rimerun::WAVE_PAUSE_SECONDS + 0.2F);

        CHECK(sortie.Wave == 2);
        CHECK(rimerun::EnemiesLeft(sortie) == 3);
    }

    TEST_CASE("SortieLastWaveHasAStrongerEnemy")
    {
        Sortie sortie;
        rimerun::StartSortie(sortie, PLAYER);
        for (int wave = 1; wave < static_cast<int>(rimerun::WAVE_COUNT); ++wave)
        {
            sortie.Enemies = {};
            Run(sortie, {}, rimerun::WAVE_PAUSE_SECONDS + 0.2F);
        }

        const bool hasAce = std::ranges::any_of(sortie.Enemies, [](const Enemy& enemy)
                                                { return enemy.IsAce && enemy.Health > rimerun::ENEMY_HEALTH; });

        CHECK(sortie.Wave == rimerun::WAVE_COUNT);
        CHECK(hasAce);
    }

    TEST_CASE("SortieClearingTheLastWaveWins")
    {
        Sortie sortie;
        rimerun::StartSortie(sortie, PLAYER);
        sortie.Wave = rimerun::WAVE_COUNT;
        sortie.Enemies = {};

        Run(sortie, {}, STEP * 1.5F);

        CHECK(sortie.Result == Outcome::Won);
    }

    TEST_CASE("SortieNoHealthLeftIsLost")
    {
        Sortie sortie;
        rimerun::StartSortie(sortie, PLAYER);

        rimerun::DamagePlayer(sortie, rimerun::FULL_HEALTH + 1.0F);
        Run(sortie, {}, STEP * 1.5F);

        CHECK(sortie.Health == 0.0F);
        CHECK(sortie.Result == Outcome::Lost);
    }

    TEST_CASE("SortieEnemyTurnsOntoThePlayerAndShoots")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, -400.0F});
        sortie.Enemies[0].GunWait = 0.0F;

        Run(sortie, {}, 15.0F);

        CHECK(sortie.Health < rimerun::FULL_HEALTH);
    }

    TEST_CASE("SortieCuesLastOneStep")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, -200.0F});
        Run(sortie, {.IsFiring = true}, STEP * 1.5F);
        const bool wasHeard = rimerun::Has(sortie, Cue::Gun);

        Run(sortie, {}, STEP * 1.5F);

        CHECK(wasHeard);
        CHECK_FALSE(rimerun::Has(sortie, Cue::Gun));
    }

    TEST_CASE("SortieLockTakesTheEnemyNearestTheNose")
    {
        Sortie sortie = WithEnemyAt({120.0F, 0.0F, -500.0F});
        sortie.Enemies[1] = sortie.Enemies[0];
        sortie.Enemies[1].Position = PLAYER.Position + Vec3{-20.0F, 0.0F, -500.0F};

        Run(sortie, {}, STEP * 1.5F);

        CHECK(sortie.LockTarget == 1);
    }

    TEST_CASE("SortieSwitchingMovesTheLockToAnotherEnemy")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, -500.0F});
        sortie.Enemies[1] = sortie.Enemies[0];
        sortie.Enemies[1].Position = PLAYER.Position + Vec3{100.0F, 0.0F, -500.0F};
        Run(sortie, {}, rimerun::LOCK_SECONDS + 0.2F);

        Run(sortie, {.IsSwitching = true}, STEP * 1.5F);

        CHECK(sortie.LockTarget == 1);
        CHECK_FALSE(rimerun::IsLocked(sortie));
    }

    TEST_CASE("SortieLockIsLostWhenTheEnemyLeavesTheNose")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, -500.0F});
        Run(sortie, {}, rimerun::LOCK_SECONDS + 0.2F);
        sortie.Enemies[0].Position = PLAYER.Position + Vec3{0.0F, 0.0F, 500.0F};

        Run(sortie, {}, STEP * 1.5F);

        CHECK_FALSE(rimerun::IsLocked(sortie));
    }

    TEST_CASE("SortieLandHidesTheEnemyFromTheLock")
    {
        const Terrain terrain{1};

        const bool isSeen = rimerun::HasSight(terrain, {-1500.0F, 100.0F, 0.0F}, {1500.0F, 100.0F, 0.0F});

        CHECK_FALSE(isSeen);
        CHECK(rimerun::HasSight(terrain, PLAYER.Position, PLAYER.Position + Vec3{0.0F, 0.0F, -500.0F}));
    }

    TEST_CASE("SortieBarrelRollShakesOffANearMissile")
    {
        Sortie sortie = WithEnemyAt({0.0F, 0.0F, 3000.0F});
        rimerun::LaunchHostile(sortie, PLAYER.Position + Vec3{0.0F, 0.0F, 150.0F}, PLAYER);
        Aircraft rolling = PLAYER;
        rolling.IsDodging = true;
        const Terrain terrain{1};

        for (int frame = 0; frame < 300; ++frame)
        {
            rimerun::StepSortie(sortie, rolling, {}, terrain, STEP);
        }

        CHECK(sortie.Health == rimerun::FULL_HEALTH);
        CHECK_FALSE(rimerun::IsUnderAttack(sortie));
    }
}  // namespace
