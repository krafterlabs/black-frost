#pragma once

#include "combat/sortie.h"
#include "flight/terrain.h"

#include <engine.h>

#include <array>

namespace rimerun
{

    enum class Spark : bfrost::u8
    {
        Fire,
        Glow,
        Smoke,
        Debris,
        Spray,
        Wreck
    };

    constexpr bfrost::usize SPARK_KINDS = 6;
    constexpr bfrost::usize PARTICLE_COUNT = 256;

    struct Particle
    {
    public:
        bfrost::Vec3 Position{0.0F};
        bfrost::Vec3 Velocity{0.0F};
        bfrost::f32 Age = 0.0F;
        bfrost::f32 Life = 0.0F;
        bfrost::f32 Size = 0.0F;
        bfrost::f32 Wait = 0.0F;
        Spark Kind = Spark::Fire;

        bool IsAlive() const
        {
            return Age < Life;
        }

        bfrost::f32 Scale() const;
    };

    class Particles
    {
    public:
        void Emit(const Particle& particle);
        void Burst(bfrost::Vec3 at, bfrost::f32 size);
        void Sparks(bfrost::Vec3 at, bfrost::f32 size = 1.0F);
        void Splash(bfrost::Vec3 at, bfrost::f32 size);
        void Step(const Terrain& terrain, bfrost::f32 seconds);
        void Clear();
        bfrost::usize CountOf(Spark kind) const;

        const std::array<Particle, PARTICLE_COUNT>& All() const [[clang::lifetimebound]]
        {
            return Pool;
        }

    private:
        bfrost::Vec3 Scatter();

    private:
        std::array<Particle, PARTICLE_COUNT> Pool{};
        bfrost::u32 Seed = 1;
        bfrost::usize Next = 0;
    };

    class Effects
    {
    public:
        void Start(bfrost::application::GameContext& context);
        void Reset(bfrost::world::World& world);
        void Watch(const Sortie& sortie, const Aircraft& player, bfrost::f32 seconds);
        void Crash(const Terrain& terrain, bfrost::Vec3 at);
        void Update(bfrost::world::World& world, const Terrain& terrain, bfrost::f32 seconds);

        const Particles& Sparks() const [[clang::lifetimebound]]
        {
            return Cloud;
        }

    private:
        void WatchEnemies(const Sortie& sortie, bool isPuffing);
        void WatchPlayer(const Sortie& sortie, const Aircraft& player, bool isPuffing);

    private:
        Particles Cloud;
        std::array<bfrost::world::EntityId, PARTICLE_COUNT> Entities{};
        std::array<bfrost::world::ModelId, SPARK_KINDS> Meshes{};
        std::array<bfrost::f32, ENEMY_COUNT> EnemyHealth{};
        std::array<bfrost::f32, BLAST_COUNT> BlastLives{};
        bfrost::f32 Health = FULL_HEALTH;
        bfrost::f32 SincePuff = 0.0F;
    };

}  // namespace rimerun
