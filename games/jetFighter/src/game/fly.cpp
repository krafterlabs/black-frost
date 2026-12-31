#include "game/rimeGame.h"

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
        return {Jet.Now().Position, Jet.Attitude(), Jet.Speed(), Jet.Doing() == Manoeuvre::BarrelRoll};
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
            StepSortie(Combat, Player(),
                       {.IsFiring = input.IsDown(Keys.Fire),
                        .IsLaunching = input.WasPressed(Keys.Launch),
                        .IsFlaring = input.WasPressed(Keys.Flare),
                        .IsSwitching = input.WasPressed(Keys.NextTarget)},
                       Land, seconds);
            Sounds.Combat.Play(Sound(context), Combat);
            if (Has(Combat, Cue::Damage))
            {
                Fx.Flash = Show::FLASH_SECONDS;
                Fx.Shake = 1.0F;
            }

            Blow.Watch(Combat, Player(), seconds);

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
        const bool wasCrashed = Jet.IsCrashed();
        Elapsed += ToTicks(seconds);
        Jet.Step(controls, Land, seconds, &Solids);
        if (Jet.IsCrashed() && !wasCrashed)
        {
            BFROST_LOG_INFO(Game, "crashed seconds={:.0f}", ToSeconds(Elapsed));
        }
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
