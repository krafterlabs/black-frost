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
            BFROST_LOG_INFO(Game, "jet crashed seconds={:.1f} x={:.0f} y={:.0f} z={:.0f}", ToSeconds(Elapsed),
                            Jet.Now().Position.x, Jet.Now().Position.y, Jet.Now().Position.z);
            Sounds.Crashed(Sound(context));
            Fx.Flash = Show::FLASH_SECONDS;
        }

        if (Playing == Mode::Sortie)
        {
            Fight(context, hasJustCrashed, seconds);
        }

        Sounds.Flying(Sound(context), Jet, IsFinished());
        ShowJet(context);
        Trail.Update(context.World, Jet, seconds);
        if (!Jet.IsCrashed())
        {
            ChaseCamera.Update(context.Camera, Jet, Land, seconds);
        }

        if (IsFinished())
        {
            Finish(context);
        }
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

        BFROST_LOG_INFO(Game, "gate passed gate={} of={} seconds={:.1f}", Run.Passed(), GATE_COUNT, Run.Seconds());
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
        BFROST_LOG_INFO(Game, "run finished mode=\"{}\" lost={} seconds={:.1f} score={}", NameOf(Playing), isLost,
                        ToSeconds(Elapsed), Combat.Score);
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
        if (Playing == Mode::Sortie)
        {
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
