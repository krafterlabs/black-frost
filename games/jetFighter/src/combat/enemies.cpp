#include "combat/parts.h"
#include "flight/flight.h"

#include <numbers>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Quat;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 SPEED = 75.0F;
        constexpr f32 TURN_RATE = 0.6F;
        constexpr f32 PITCH_RATE = 0.6F;
        constexpr f32 PITCH_LIMIT = 0.5F;
        constexpr f32 CLEARANCE = 70.0F;
        constexpr f32 BREAK_RANGE = 180.0F;
        constexpr f32 BREAK_SECONDS = 4.0F;
        constexpr f32 GUN_RANGE = 500.0F;
        constexpr f32 GUN_CONE = 0.12F;
        constexpr f32 GUN_PERIOD = 0.3F;
        constexpr f32 SHOT_SPEED = 550.0F;
        constexpr f32 MISSILE_NEAR = 250.0F;
        constexpr f32 MISSILE_FAR = 900.0F;
        constexpr f32 MISSILE_CONE = 0.3F;
        constexpr f32 MISSILE_PERIOD = 14.0F;
        constexpr f32 ACE_MISSILE_PERIOD = 8.0F;

        void Turn(Enemy& enemy, Vec3 to, f32 seconds)
        {
            const f32 heading = std::remainder(std::atan2(to.x, -to.z) - enemy.Heading, 2.0F * std::numbers::pi_v<f32>);
            const f32 pitch = std::clamp(std::atan2(to.y, std::hypot(to.x, to.z)), -PITCH_LIMIT, PITCH_LIMIT);
            enemy.Heading += std::clamp(heading, -TURN_RATE * seconds, TURN_RATE * seconds);
            enemy.Pitch += std::clamp(pitch - enemy.Pitch, -PITCH_RATE * seconds, PITCH_RATE * seconds);
        }

        void Shoot(Sortie& sortie, Enemy& enemy, const Aircraft& player)
        {
            const Vec3 to = player.Position - enemy.Position;
            const f32 range = glm::length(to);
            const f32 angle = AngleBetween(Forward(enemy.Attitude()), to);
            if (enemy.GunWait <= 0.0F && range < GUN_RANGE && angle < GUN_CONE)
            {
                const Vec3 lead = Forward(player.Attitude) * player.Speed * (range / SHOT_SPEED);
                Fire(sortie, {enemy.Position, glm::normalize(to + lead) * SHOT_SPEED, 1.2F, true});
                enemy.GunWait = GUN_PERIOD;
            }

            if (enemy.MissileWait <= 0.0F && range > MISSILE_NEAR && range < MISSILE_FAR && angle < MISSILE_CONE)
            {
                LaunchHostile(sortie, enemy.Position, player);
                enemy.MissileWait = enemy.IsAce ? ACE_MISSILE_PERIOD : MISSILE_PERIOD;
            }
        }
    }  // namespace

    Quat Enemy::Attitude() const
    {
        return glm::angleAxis(-Heading, Vec3{0.0F, 1.0F, 0.0F}) * glm::angleAxis(Pitch, Vec3{1.0F, 0.0F, 0.0F});
    }

    void StepEnemies(Sortie& sortie, const Aircraft& player, const Terrain& terrain, f32 seconds)
    {
        for (Enemy& enemy : sortie.Enemies)
        {
            if (!enemy.IsAlive())
            {
                continue;
            }

            enemy.GunWait -= seconds;
            enemy.MissileWait -= seconds;
            enemy.Breaking -= seconds;
            Vec3 to = player.Position - enemy.Position;
            if (glm::length(to) < BREAK_RANGE)
            {
                enemy.Breaking = BREAK_SECONDS;
            }

            if (enemy.Breaking > 0.0F)
            {
                to = {-to.x + to.z, 0.0F, -to.z - to.x};
            }

            const Vec3 next = enemy.Position + Forward(enemy.Attitude()) * (SPEED * 2.0F);
            const f32 floor = terrain.Surface(next.x, next.z) + CLEARANCE;
            if (enemy.Position.y < floor || next.y < floor)
            {
                to.y = std::max(to.y, std::hypot(to.x, to.z));
            }

            Turn(enemy, to, seconds);
            enemy.Position += Forward(enemy.Attitude()) * SPEED * seconds;
            enemy.Position.y = std::max(enemy.Position.y, terrain.Surface(enemy.Position.x, enemy.Position.z) + 5.0F);
            if (enemy.Breaking <= 0.0F)
            {
                Shoot(sortie, enemy, player);
            }
        }
    }

}  // namespace rimerun
