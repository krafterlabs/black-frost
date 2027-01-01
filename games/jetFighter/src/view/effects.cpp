#include "view/effects.h"

#include "flight/flight.h"
#include "view/combatModels.h"

#include <algorithm>
#include <cmath>
#include <format>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Transform;
    using bfrost::u32;
    using bfrost::usize;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 GRAVITY = 30.0F;
        constexpr f32 SMOKE_RISE = 5.0F;
        constexpr f32 DRAG = 1.6F;
        constexpr f32 WRECK_PUFF_SECONDS = 0.04F;
        constexpr f32 TRAIL_SECONDS = 0.05F;
        constexpr f32 HURT_HEALTH = 50.0F;
        constexpr f32 WRECK_SPEED = 60.0F;
        constexpr f32 OWN_HIT_SIZE = 0.2F;
        constexpr f32 TRAIL_GAP = 40.0F;
        constexpr f32 SEEN_AT_RANGE = 2.2F;

        f32 Unit(u32& seed)
        {
            seed = seed * 1664525U + 1013904223U;
            return static_cast<f32>(seed >> 16U) / 65535.0F;
        }
    }  // namespace

    f32 Particle::Scale() const
    {
        if (!IsAlive())
        {
            return 0.0F;
        }

        const f32 part = Age / Life;
        switch (Kind)
        {
        case Spark::Fire:
        case Spark::Glow:
            return Size * std::min(part * 5.0F + 0.3F, 1.0F) * (1.0F - part * part);
        case Spark::Smoke:
            return Size * (0.4F + part) * std::min((1.0F - part) * 3.0F, 1.0F);
        default:
            return Size * std::min((1.0F - part) * 4.0F, 1.0F);
        }
    }

    void Particles::Emit(const Particle& particle)
    {
        Pool[Next] = particle;
        Next = (Next + 1) % PARTICLE_COUNT;
    }

    Vec3 Particles::Scatter()
    {
        const Vec3 way{Unit(Seed) - 0.5F, Unit(Seed) - 0.5F, Unit(Seed) - 0.5F};
        return way * 2.0F;
    }

    void Particles::Burst(Vec3 at, f32 size)
    {
        Emit({.Position = at, .Life = 0.6F, .Size = 9.0F * size, .Kind = Spark::Glow});
        for (int ball = 0; ball < 7; ++ball)
        {
            Emit({.Position = at + Scatter() * (4.0F * size),
                  .Velocity = Scatter() * (22.0F * size),
                  .Life = 0.9F + Unit(Seed) * 0.6F,
                  .Size = (3.0F + Unit(Seed) * 3.0F) * size,
                  .Kind = Spark::Fire});
        }

        for (int puff = 0; puff < 8; ++puff)
        {
            Emit({.Position = at + Scatter() * (6.0F * size),
                  .Velocity = Scatter() * (10.0F * size),
                  .Life = 1.6F + Unit(Seed),
                  .Size = (2.0F + Unit(Seed) * 1.5F) * size,
                  .Kind = Spark::Smoke});
        }

        for (int piece = 0; piece < 10; ++piece)
        {
            Emit({.Position = at,
                  .Velocity = Scatter() * (45.0F * size),
                  .Life = 1.2F + Unit(Seed),
                  .Size = (0.3F + Unit(Seed) * 0.5F) * size,
                  .Kind = Spark::Debris});
        }
    }

    void Particles::Sparks(Vec3 at, f32 size)
    {
        for (int spark = 0; spark < 4; ++spark)
        {
            Emit({.Position = at + Scatter() * (3.0F * size),
                  .Velocity = Scatter() * (35.0F * size),
                  .Life = 0.25F + Unit(Seed) * 0.2F,
                  .Size = size,
                  .Kind = Spark::Glow});
        }
    }

    void Particles::Splash(Vec3 at, f32 size)
    {
        for (int drop = 0; drop < 24; ++drop)
        {
            const Vec3 way = Scatter();
            Emit({.Position = at,
                  .Velocity = Vec3{way.x * 18.0F, 18.0F + std::abs(way.y) * 30.0F, way.z * 18.0F} * size,
                  .Life = 1.0F + Unit(Seed),
                  .Size = (1.0F + Unit(Seed) * 2.0F) * size,
                  .Kind = Spark::Spray});
        }
    }

    void Particles::Step(const Terrain& terrain, f32 seconds)
    {
        for (usize at = 0; at < PARTICLE_COUNT; ++at)
        {
            Particle& one = Pool[at];
            if (!one.IsAlive())
            {
                continue;
            }

            one.Age += seconds;
            const bool isFalling = one.Kind == Spark::Debris || one.Kind == Spark::Spray || one.Kind == Spark::Wreck;
            if (isFalling)
            {
                one.Velocity.y -= GRAVITY * seconds;
            }
            else
            {
                one.Velocity *= std::exp(-DRAG * seconds);
                one.Velocity.y += one.Kind == Spark::Smoke ? SMOKE_RISE * seconds : 0.0F;
            }

            one.Position += one.Velocity * seconds;
            if (one.Kind != Spark::Wreck)
            {
                continue;
            }

            one.Wait -= seconds;
            if (one.Position.y <= terrain.Surface(one.Position.x, one.Position.z))
            {
                const Vec3 ground = one.Position;
                const f32 size = one.Size;
                one.Life = 0.0F;
                terrain.Height(ground.x, ground.z) < SEA_LEVEL ? Splash(ground, size * 1.5F) : Burst(ground, size);
            }
            else if (one.Wait <= 0.0F)
            {
                one.Wait = WRECK_PUFF_SECONDS;
                Emit({.Position = one.Position, .Life = 1.4F, .Size = 2.5F * one.Size, .Kind = Spark::Smoke});
            }
        }
    }

    void Particles::Clear()
    {
        Pool = {};
        Next = 0;
    }

    usize Particles::CountOf(Spark kind) const
    {
        return static_cast<usize>(
            std::ranges::count_if(Pool, [kind](const Particle& one) { return one.IsAlive() && one.Kind == kind; }));
    }

    void Effects::Start(bfrost::application::GameContext& context)
    {
        for (usize kind = 0; kind < SPARK_KINDS; ++kind)
        {
            const Model model = SparkModel(static_cast<Spark>(kind));
            Meshes[kind] = context.Models.Add(model.Corners, model.Tints);
        }

        u32 number = 0;
        for (bfrost::world::EntityId& entity : Entities)
        {
            entity = context.World.Create();
            context.World.Add<Transform>(entity, {.Scale = Vec3{0.0F}});
            context.World.Add<bfrost::world::Name>(entity, {std::format("Particle {}", ++number)});
            context.World.Add<bfrost::world::Shape>(entity, {.Tint = {}, .Model = Meshes[0], .IsHidden = true});
        }
    }

    void Effects::Reset(bfrost::world::World& world)
    {
        Cloud.Clear();
        EnemyHealth = {};
        BlastLives = {};
        Health = FULL_HEALTH;
        SincePuff = 0.0F;
        for (const bfrost::world::EntityId entity : Entities)
        {
            world.Find<bfrost::world::Shape>(entity)->IsHidden = true;
        }
    }

    void Effects::Watch(const Sortie& sortie, const Aircraft& player, f32 seconds)
    {
        SincePuff += seconds;
        const bool isPuffing = SincePuff >= TRAIL_SECONDS;
        SincePuff = isPuffing ? 0.0F : SincePuff;
        for (usize at = 0; at < BLAST_COUNT; ++at)
        {
            const Blast& blast = sortie.Blasts[at];
            if (blast.Life > BlastLives[at])
            {
                Cloud.Burst(blast.Position, blast.Size * SEEN_AT_RANGE);
            }

            BlastLives[at] = std::max(blast.Life, 0.0F);
        }

        for (const Missile& missile : sortie.Missiles)
        {
            if (isPuffing && missile.Life > 0.0F && glm::length(missile.Position - player.Position) > TRAIL_GAP)
            {
                Cloud.Emit({.Position = missile.Position, .Life = 0.9F, .Size = 1.4F, .Kind = Spark::Smoke});
            }
        }

        WatchEnemies(sortie, isPuffing);
        WatchPlayer(sortie, player, isPuffing);
    }

    void Effects::WatchEnemies(const Sortie& sortie, bool isPuffing)
    {
        for (usize at = 0; at < ENEMY_COUNT; ++at)
        {
            const Enemy& enemy = sortie.Enemies[at];
            const f32 before = EnemyHealth[at];
            const f32 full = enemy.IsAce ? ENEMY_HEALTH * 4.0F : ENEMY_HEALTH;
            if (enemy.Health < before)
            {
                Cloud.Sparks(enemy.Position);
                if (!enemy.IsAlive())
                {
                    Cloud.Emit({.Position = enemy.Position,
                                .Velocity = Forward(enemy.Attitude()) * WRECK_SPEED,
                                .Life = 8.0F,
                                .Size = enemy.IsAce ? 2.2F : 1.3F,
                                .Kind = Spark::Wreck});
                }
            }

            if (isPuffing && enemy.IsAlive() && enemy.Health <= full * 0.5F)
            {
                Cloud.Emit({.Position = enemy.Position, .Life = 1.2F, .Size = 2.4F, .Kind = Spark::Smoke});
            }

            EnemyHealth[at] = std::max(enemy.Health, 0.0F);
        }
    }

    void Effects::WatchPlayer(const Sortie& sortie, const Aircraft& player, bool isPuffing)
    {
        const Vec3 tail = player.Position - Forward(player.Attitude) * 9.0F;
        if (sortie.Health < Health)
        {
            Cloud.Sparks(player.Position, OWN_HIT_SIZE);
        }

        if (isPuffing && sortie.Health < HURT_HEALTH && sortie.Health > 0.0F)
        {
            Cloud.Emit({.Position = tail, .Life = 0.8F, .Size = 1.0F, .Kind = Spark::Smoke});
        }

        Health = sortie.Health;
    }

    void Effects::Crash(const Terrain& terrain, Vec3 at)
    {
        const bool isWater = terrain.Height(at.x, at.z) < SEA_LEVEL;
        isWater ? Cloud.Splash(at, 2.0F) : Cloud.Burst(at, 1.8F);
    }

    void Effects::Update(bfrost::world::World& world, const Terrain& terrain, f32 seconds)
    {
        Cloud.Step(terrain, seconds);
        for (usize at = 0; at < PARTICLE_COUNT; ++at)
        {
            const Particle& one = Cloud.All()[at];
            bfrost::world::Shape& shape = *world.Find<bfrost::world::Shape>(Entities[at]);
            shape.IsHidden = !one.IsAlive();
            if (shape.IsHidden)
            {
                continue;
            }

            shape.Model = Meshes[static_cast<usize>(one.Kind)];
            const f32 tumble = one.Age * 4.0F + static_cast<f32>(at);
            *world.Find<Transform>(Entities[at]) = {
                one.Position, glm::angleAxis(tumble, glm::normalize(Vec3{0.5F, 0.7F, 0.3F})), Vec3{one.Scale()}};
        }
    }

}  // namespace rimerun
