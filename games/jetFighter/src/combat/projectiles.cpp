#include "combat/parts.h"

namespace rimerun
{
    using bfrost::f32;
    using bfrost::usize;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 SHOT_DAMAGE = 6.0F;
        constexpr f32 HOSTILE_SHOT_DAMAGE = 4.0F;
        constexpr f32 MISSILE_DAMAGE = 100.0F;
        constexpr f32 HOSTILE_MISSILE_DAMAGE = 30.0F;
        constexpr f32 ENEMY_RADIUS = 10.0F;
        constexpr f32 ACE_RADIUS = 18.0F;
        constexpr f32 PLAYER_RADIUS = 7.0F;
        constexpr f32 FUSE_RADIUS = 14.0F;
        constexpr f32 MISSILE_TURN = 2.5F;
        constexpr f32 FLARE_FALL = 20.0F;
        constexpr f32 DODGE_REACH = 160.0F;

        bool IsBuried(const Terrain& terrain, Vec3 at)
        {
            return at.y < terrain.Surface(at.x, at.z);
        }

        bool Passes(Vec3 from, Vec3 to, Vec3 centre, f32 radius)
        {
            const Vec3 path = to - from;
            const f32 length = glm::dot(path, path);
            const f32 along = length > 0.0F ? std::clamp(glm::dot(centre - from, path) / length, 0.0F, 1.0F) : 0.0F;
            return glm::length(from + path * along - centre) <= radius;
        }

        void StepShot(Sortie& sortie, Shot& shot, const Aircraft& player, const Terrain& terrain, f32 seconds)
        {
            const Vec3 from = shot.Position;
            shot.Position += shot.Velocity * seconds;
            shot.Life -= seconds;
            if (IsBuried(terrain, shot.Position))
            {
                shot.Life = 0.0F;
                return;
            }

            if (shot.IsHostile)
            {
                if (Passes(from, shot.Position, player.Position, PLAYER_RADIUS))
                {
                    DamagePlayer(sortie, HOSTILE_SHOT_DAMAGE);
                    shot.Life = 0.0F;
                }

                return;
            }

            for (usize at = 0; at < ENEMY_COUNT; ++at)
            {
                const Enemy& enemy = sortie.Enemies[at];
                if (enemy.IsAlive() &&
                    Passes(from, shot.Position, enemy.Position, enemy.IsAce ? ACE_RADIUS : ENEMY_RADIUS))
                {
                    DamageEnemy(sortie, at, SHOT_DAMAGE);
                    shot.Life = 0.0F;
                    return;
                }
            }
        }

        Vec3 Goal(const Sortie& sortie, const Missile& missile, const Aircraft& player)
        {
            if (missile.IsDecoyed)
            {
                return sortie.Flares[missile.Target].Position;
            }

            return missile.IsHostile ? player.Position : sortie.Enemies[missile.Target].Position;
        }

        void Arrive(Sortie& sortie, Missile& missile)
        {
            missile.Life = 0.0F;
            if (missile.IsDecoyed)
            {
                Explode(sortie, missile.Position, 0.5F);
            }
            else if (missile.IsHostile)
            {
                Explode(sortie, missile.Position, 0.5F);
                DamagePlayer(sortie, HOSTILE_MISSILE_DAMAGE);
            }
            else
            {
                DamageEnemy(sortie, missile.Target, MISSILE_DAMAGE);
            }
        }

        void StepMissile(Sortie& sortie, Missile& missile, const Aircraft& player, const Terrain& terrain,
                         f32 seconds)
        {
            const Vec3 goal = Goal(sortie, missile, player);
            const f32 speed = glm::length(missile.Velocity);
            const Vec3 ahead = missile.Velocity / speed;
            const Vec3 wanted = glm::normalize(goal - missile.Position);
            const f32 angle = AngleBetween(ahead, wanted);
            if (player.IsDodging && missile.IsHostile && !missile.IsDecoyed && !missile.IsLost &&
                glm::length(player.Position - missile.Position) < DODGE_REACH)
            {
                missile.IsLost = true;
                Say(sortie, "MISSILE EVADED");
            }

            const f32 turn = missile.IsLost ? 0.0F : MISSILE_TURN * seconds;
            const f32 part = angle > 0.0F ? std::min(turn / angle, 1.0F) : 0.0F;
            missile.Velocity = glm::normalize(glm::mix(ahead, wanted, part)) * speed;

            const Vec3 from = missile.Position;
            missile.Position += missile.Velocity * seconds;
            missile.Life -= seconds;
            if (IsBuried(terrain, missile.Position))
            {
                missile.Life = 0.0F;
                Explode(sortie, missile.Position, 0.5F);
            }
            else if (!missile.IsLost && Passes(from, missile.Position, goal, FUSE_RADIUS))
            {
                Arrive(sortie, missile);
            }
        }
    }  // namespace

    bool IsUnderAttack(const Sortie& sortie)
    {
        return std::ranges::any_of(sortie.Missiles, [](const Missile& missile)
                                   { return missile.Life > 0.0F && missile.IsHostile && !missile.IsDecoyed && !missile.IsLost; });
    }

    void StepProjectiles(Sortie& sortie, const Aircraft& player, const Terrain& terrain, f32 seconds)
    {
        for (Flare& flare : sortie.Flares)
        {
            flare.Position.y -= FLARE_FALL * seconds;
            flare.Life -= seconds;
        }

        for (Shot& shot : sortie.Shots)
        {
            if (shot.Life > 0.0F)
            {
                StepShot(sortie, shot, player, terrain, seconds);
            }
        }

        for (Missile& missile : sortie.Missiles)
        {
            if (missile.Life > 0.0F)
            {
                StepMissile(sortie, missile, player, terrain, seconds);
            }
        }
    }

}  // namespace rimerun
