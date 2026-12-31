#include "game/rimeGame.h"

#include <base/diagnostics/log.h>

#include <cmath>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Transform;
    using bfrost::Vec3;
    using bfrost::application::GameContext;

    namespace
    {
        constexpr f32 CRASH_DAMAGE = 34.0F;
    }  // namespace

    Aircraft RimeGame::Player() const
    {
        return {Jet.Now().Position, Jet.Attitude(), Jet.Speed()};
    }

    void RimeGame::Fight(GameContext& context, bool hasJustCrashed, f32 seconds)
    {
        const bfrost::application::InputActions& input = context.Input;
        if (hasJustCrashed)
        {
            DamagePlayer(Combat, CRASH_DAMAGE);
        }

        if (!Jet.IsCrashed())
        {
            const bfrost::u32 downed = Combat.Downed;
            const bfrost::u32 wave = Combat.Wave;
            StepSortie(Combat, Player(),
                       {.IsFiring = input.IsDown(Keys.Fire),
                        .IsLaunching = input.WasPressed(Keys.Launch),
                        .IsFlaring = input.WasPressed(Keys.Flare)},
                       Land, seconds);
            Sounds.Combat.Play(Sound(context), Combat);
            if (Combat.Downed != downed)
            {
                BFROST_LOG_INFO(Game, "enemy destroyed total={} score={}", Combat.Downed, Combat.Score);
            }

            if (Combat.Wave != wave)
            {
                BFROST_LOG_INFO(Game, "wave started wave={}", Combat.Wave);
            }

            if (Has(Combat, Cue::Launch))
            {
                BFROST_LOG_TRACE(Game, "missile launched left={}", Combat.MissilesLeft);
            }

            if (Has(Combat, Cue::Damage))
            {
                Fx.Flash = Show::FLASH_SECONDS;
                BFROST_LOG_TRACE(Game, "player hit health={:.0f}", Combat.Health);
            }

            Battle.Show(context.World, Combat, Player());
        }
    }

    void RimeGame::SnapView(GameContext& context)
    {
        ShowJet(context);
        ChaseCamera.Update(context.Camera, Jet, Land, 0.0F);
    }

    void RimeGame::Fly(const Controls& controls, f32 seconds)
    {
        Elapsed += ToTicks(seconds);
        Jet.Step(controls, Land, seconds);
    }

    void RimeGame::ShowJet(GameContext& context)
    {
        const Transform pose{Jet.Now().Position, Jet.Attitude(), Vec3{1.0F}};
        const bool isShown = !ChaseCamera.IsCockpit() && !Jet.IsCrashed();
        const f32 flicker = 0.85F + 0.15F * std::sin(ToSeconds(Elapsed) * 47.0F);

        *context.World.Find<Transform>(Body) = pose;
        context.World.Find<bfrost::world::Shape>(Body)->IsHidden = !isShown;
        Surfaces.Show(context.World, pose, Elapsed, isShown);

        Transform& flame = *context.World.Find<Transform>(Flame);
        flame = pose;
        flame.Scale = Vec3{isShown && Jet.IsBoosting() ? 1.0F : 0.0F};
        flame.Scale.z *= flicker;
    }

}  // namespace rimerun
