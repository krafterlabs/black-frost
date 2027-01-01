#include "game/rimeGame.h"

#include <base/diagnostics/log.h>

#include <algorithm>
#include <cmath>
#include <optional>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Transform;
    using bfrost::Vec3;
    using bfrost::application::GameContext;

    namespace
    {
        constexpr f32 HULL_ALARM = 35.0F;
    }  // namespace

    void RimeGame::Advance(GameContext& context, f32 seconds)
    {
        const bool wasCrashed = Jet.IsCrashed();
        const Vec3 from = Jet.Now().Position;
        Fly(Keys.Read(context.Input), seconds);
        if (Playing == Mode::GateRun)
        {
            PassGates(context, wasCrashed ? Jet.Now().Position : from, seconds);
        }

        const bool hasJustCrashed = !wasCrashed && Jet.IsCrashed();
        if (hasJustCrashed)
        {
            BFROST_LOG_INFO(Game, "jet crashed x={:.0f} y={:.0f} z={:.0f}", Jet.Now().Position.x, Jet.Now().Position.y,
                            Jet.Now().Position.z);
            Sounds.Crashed(Sound(context));
            Fx.Flash = Show::FLASH_SECONDS;
            Fx.Shake = 1.8F;
            Blow.Crash(Land, Jet.Now().Position);
        }

        if (Playing == Mode::Sortie)
        {
            Fight(context, hasJustCrashed, seconds);
        }

        Sounds.Flying(Sound(context), Jet, IsFinished(), Warnings());
        Blow.Update(context.World, Land, seconds);
        ShowJet(context);
        Trail.Update(context.World, Jet, seconds);
        ChaseCamera.Update(context.Camera, Jet, Land, seconds);
        ShakeView(context.Camera, Fx.Shake, ToSeconds(Elapsed));

        if (IsFinished())
        {
            Finish(context);
        }
    }

    Alerts RimeGame::Warnings() const
    {
        Alerts alerts{.IsGroundClose = IsHeadingForImpact(Jet, Land)};
        if (Playing == Mode::Sortie)
        {
            alerts.IsHullLow = Combat.Health <= HULL_ALARM;
            alerts.IsLocked = IsLocked(Combat);
            alerts.Tracking = std::min(Combat.LockedFor / LOCK_SECONDS, 1.0F);
        }

        return alerts;
    }

    void RimeGame::PassGates(GameContext& context, Vec3 from, f32 seconds)
    {
        const bfrost::usize passed = Run.Passed();
        const std::optional<f32> best = Run.Best();
        Run.Step(from, Jet.Now().Position, ToTicks(seconds));
        Markers.ShowRace(context.World, Run.Passed());
        if (Run.Passed() == passed)
        {
            return;
        }

        Fx.Pop = Show::POP_SECONDS;
        Fx.IsNewBest = Run.IsFinished() && (!best || Run.Seconds() < *best);
        if (!Run.IsFinished())
        {
            Sounds.Play(Sound(context), Chime::Gate);
        }
    }

    void RimeGame::Finish(GameContext& context)
    {
        const bool isLost = Playing == Mode::Sortie && Combat.Result == Outcome::Lost;
        BFROST_LOG_INFO(Game, "run finished mode={} lost={}", static_cast<int>(Playing), isLost);
        Fx.OpenResult();
        Sounds.Play(Sound(context), isLost ? Chime::Lose : Chime::Finish);
        if (isLost)
        {
            ShootDown(Combat, Jet.Now().Position);
            context.World.Find<bfrost::world::Shape>(Body)->IsHidden = true;
            context.World.Find<Transform>(Flame)->Scale = Vec3{0.0F};
            Surfaces.Hide(context.World);
        }
    }

    void RimeGame::Linger(GameContext& context, f32 seconds)
    {
        Sounds.Flying(Sound(context), Jet, true);
        Blow.Update(context.World, Land, seconds);
        if (Playing == Mode::Sortie)
        {
            Blow.Watch(Combat, Player(), seconds);
            AgeBlasts(Combat, seconds);
            Battle.Show(context.World, Combat, Player());
        }
    }

    void RimeGame::CountDown(GameContext& context, f32 seconds)
    {
        const f32 left = std::max(Fx.Countdown - seconds, 0.0F);
        if (left <= 0.0F)
        {
            Fx.Go = Show::GO_SECONDS;
            Sounds.Play(Sound(context), Chime::Go);
        }
        else if (std::ceil(left) < std::ceil(Fx.Countdown))
        {
            Sounds.Play(Sound(context), Chime::Count);
        }

        Fx.Countdown = left;
        Sounds.Flying(Sound(context), Jet, false);
        SnapView(context);
    }

}  // namespace rimerun
