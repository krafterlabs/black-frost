#include "view/combatView.h"

#include "flight/flight.h"
#include "view/combatModels.h"

#include <algorithm>
#include <cmath>
#include <format>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Transform;
    using bfrost::usize;
    using bfrost::Vec3;
    using bfrost::world::EntityId;
    using bfrost::world::ModelId;
    using bfrost::world::Shape;
    using bfrost::world::World;

    namespace
    {
        constexpr f32 MISSILE_SPIN = 9.0F;
        constexpr f32 MARKER_RANGE = 180.0F;
        constexpr f32 LOCK_HIDE_RANGE = 80.0F;

        ModelId AddMesh(bfrost::application::GameContext& context, const Model& model)
        {
            return context.Models.Add(model.Corners, model.Tints);
        }

        EntityId Add(World& world, ModelId model, std::string name)
        {
            const EntityId entity = world.Create();
            world.Add<bfrost::world::Name>(entity, {std::move(name)});
            world.Add<Transform>(entity, {});
            world.Add<Shape>(entity, {.Tint = {}, .Model = model, .IsHidden = true});
            return entity;
        }

        void Hide(World& world, EntityId entity)
        {
            world.Find<Shape>(entity)->IsHidden = true;
        }

        void Place(World& world, EntityId entity, const Transform& at)
        {
            *world.Find<Transform>(entity) = at;
            world.Find<Shape>(entity)->IsHidden = false;
        }

        bfrost::Quat Along(Vec3 velocity)
        {
            const f32 heading = HeadingTo(velocity);
            const f32 pitch = PitchTo(velocity);
            return glm::angleAxis(-heading, Vec3{0.0F, 1.0F, 0.0F}) * glm::angleAxis(pitch, Vec3{1.0F, 0.0F, 0.0F});
        }
    }  // namespace

    void CombatView::Start(bfrost::application::GameContext& context)
    {
        World& world = context.World;
        Fighter = context.Models.Find("enemy");
        Ace = context.Models.Find("ace");
        Tracer = AddMesh(context, TracerModel());
        HostileTracer = AddMesh(context, HostileTracerModel());
        bfrost::assets::MeshData casing = context.Assets.Mesh("missile-mica.mesh");
        const ModelId missile =
            AddMesh(context, MissileModel({.Corners = std::move(casing.Corners), .Tints = std::move(casing.Tints)}));
        const ModelId flare = AddMesh(context, FlareModel());
        const ModelId blast = AddMesh(context, BlastModel());
        const ModelId marker = AddMesh(context, MarkerModel());
        Locking = AddMesh(context, LockModel(false));
        Locked = AddMesh(context, LockModel(true));
        for (usize at = 0; at < ENEMY_COUNT; ++at)
        {
            Enemies[at] = Add(world, Fighter, std::format("Enemy {}", at + 1));
            Markers[at] = Add(world, marker, std::format("Enemy marker {}", at + 1));
        }

        const auto fill = [&world](auto& entities, ModelId model, std::string_view name)
        {
            usize number = 0;
            std::ranges::generate(entities, [&] { return Add(world, model, std::format("{} {}", name, ++number)); });
        };

        fill(Shots, Tracer, "Tracer");
        fill(Missiles, missile, "Missile");
        fill(Flares, flare, "Flare");
        fill(Blasts, blast, "Blast");
        Lock = Add(world, Locking, "Lock marker");
    }

    void CombatView::Show(World& world, const Sortie& sortie, const Aircraft& player)
    {
        ShowEnemies(world, sortie, player);
        ShowLock(world, sortie, player);
        ShowProjectiles(world, sortie);
    }

    void CombatView::Hide(World& world)
    {
        const auto hide = [&world](const auto& entities)
        {
            for (const EntityId entity : entities)
            {
                rimerun::Hide(world, entity);
            }
        };

        hide(Enemies);
        hide(Markers);
        hide(Shots);
        hide(Missiles);
        hide(Flares);
        hide(Blasts);
        rimerun::Hide(world, Lock);
    }

    void CombatView::ShowEnemies(World& world, const Sortie& sortie, const Aircraft& player)
    {
        for (usize at = 0; at < ENEMY_COUNT; ++at)
        {
            const Enemy& enemy = sortie.Enemies[at];
            if (!enemy.IsAlive())
            {
                rimerun::Hide(world, Enemies[at]);
                rimerun::Hide(world, Markers[at]);
                continue;
            }

            const f32 range = glm::length(enemy.Position - player.Position);
            world.Find<Shape>(Enemies[at])->Model = enemy.IsAce ? Ace : Fighter;
            Place(world, Enemies[at], {enemy.Position, enemy.Attitude(), Vec3{1.0F}});
            Place(world, Markers[at], {enemy.Position, player.Attitude, Vec3{std::max(range / MARKER_RANGE, 1.0F)}});
        }
    }

    void CombatView::ShowLock(World& world, const Sortie& sortie, const Aircraft& player)
    {
        const Enemy& target = sortie.Enemies[sortie.LockTarget];
        if (sortie.LockedFor <= 0.0F || !target.IsAlive() ||
            glm::length(target.Position - player.Position) < LOCK_HIDE_RANGE)
        {
            rimerun::Hide(world, Lock);
            return;
        }

        const f32 left = std::max(1.0F - sortie.LockedFor / LOCK_SECONDS, 0.0F);
        const f32 range = glm::length(target.Position - player.Position);
        world.Find<Shape>(Lock)->Model = IsLocked(sortie) ? Locked : Locking;
        Place(world, Lock,
              {target.Position, player.Attitude, Vec3{std::max(range / MARKER_RANGE, 1.0F) * (1.0F + left * 2.0F)}});
    }

    void CombatView::ShowProjectiles(World& world, const Sortie& sortie)
    {
        for (usize at = 0; at < SHOT_COUNT; ++at)
        {
            const Shot& shot = sortie.Shots[at];
            if (shot.Life <= 0.0F)
            {
                rimerun::Hide(world, Shots[at]);
                continue;
            }

            world.Find<Shape>(Shots[at])->Model = shot.IsHostile ? HostileTracer : Tracer;
            Place(world, Shots[at], {shot.Position, Along(shot.Velocity), Vec3{1.0F}});
        }

        for (usize at = 0; at < MISSILE_COUNT; ++at)
        {
            const Missile& missile = sortie.Missiles[at];
            const bfrost::Quat spin = glm::angleAxis(missile.Life * MISSILE_SPIN, Vec3{0.0F, 0.0F, 1.0F});
            missile.Life > 0.0F
                ? Place(world, Missiles[at], {missile.Position, Along(missile.Velocity) * spin, Vec3{1.0F}})
                : rimerun::Hide(world, Missiles[at]);
        }

        for (usize at = 0; at < FLARE_COUNT; ++at)
        {
            const Flare& flare = sortie.Flares[at];
            flare.Life > 0.0F ? Place(world, Flares[at], {flare.Position, {1.0F, 0.0F, 0.0F, 0.0F}, Vec3{1.0F}})
                              : rimerun::Hide(world, Flares[at]);
        }

        for (usize at = 0; at < BLAST_COUNT; ++at)
        {
            const Blast& blast = sortie.Blasts[at];
            const f32 grown = 2.0F + std::max(1.0F - blast.Life / BLAST_SECONDS, 0.0F) * 14.0F;
            blast.Life > 0.0F
                ? Place(world, Blasts[at], {blast.Position, {1.0F, 0.0F, 0.0F, 0.0F}, Vec3{grown * blast.Size}})
                : rimerun::Hide(world, Blasts[at]);
        }
    }

}  // namespace rimerun
