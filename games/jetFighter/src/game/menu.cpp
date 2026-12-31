#include "game/rimeGame.h"

#include <base/diagnostics/log.h>

#include <algorithm>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Transform;
    using bfrost::Vec3;
    using bfrost::application::GameContext;

    namespace
    {
        constexpr std::array<Mode, 3> CHOICES{Mode::GateRun, Mode::Sortie, Mode::FreeFlight};
        constexpr bfrost::u32 CONTROLS_CHOICE = CHOICES.size();
        constexpr f32 SORTIE_HEIGHT = 220.0F;

        Pose StartOf(Mode mode, const Race& race)
        {
            Pose start = START_POSE;
            if (mode == Mode::GateRun)
            {
                const Vec3 to = race.Gates().front().Centre - start.Position;
                start.Heading = HeadingTo(to);
            }
            else if (mode == Mode::Sortie)
            {
                start.Position.y = SORTIE_HEIGHT;
            }

            return start;
        }
    }  // namespace

    void RimeGame::OpenStartScreen(GameContext& context)
    {
        BFROST_LOG_INFO(Game, "start screen opened");
        Playing = Mode::StartScreen;
        IsPaused = false;
        Drifted = 0.0F;
        context.Input.SetCursorCaptured(false);
        context.World.Find<bfrost::world::Shape>(Body)->IsHidden = true;
        context.World.Find<Transform>(Flame)->Scale = Vec3{0.0F};
        Surfaces.Hide(context.World);
        Trail.Clear(context.World);
        Markers.Hide(context.World);
        Battle.Hide(context.World);
        Fx.Open();
        DriftAlongValley(context.Camera, Drifted);
        Sounds.Menu(Sound(context));
    }

    void RimeGame::UpdateStartScreen(GameContext& context, f32 seconds)
    {
        if (Fx.IsReadingControls)
        {
            if (context.Input.WasPressed(Keys.Confirm) || context.Input.WasPressed(Keys.Pause))
            {
                Fx.IsReadingControls = false;
                Sounds.Play(Sound(context), Chime::Confirm);
            }
        }
        else if (context.Input.WasPressed(Keys.Confirm))
        {
            Sounds.Play(Sound(context), Chime::Confirm);
            if (Choice != CONTROLS_CHOICE)
            {
                StartFlying(context, CHOICES[Choice]);
                return;
            }

            Fx.IsReadingControls = true;
        }
        else if (context.Input.WasPressed(Keys.Climb))
        {
            const bool isUp = context.Input.Axis(Keys.Climb) > 0.0F;
            const bfrost::u32 previous = Choice;
            Choice = isUp ? std::max(Choice, 1U) - 1U : std::min(Choice + 1U, CONTROLS_CHOICE);
            if (Choice != previous)
            {
                Sounds.Play(Sound(context), Chime::Move);
            }
        }

        Drifted += seconds;
        DriftAlongValley(context.Camera, Drifted);
        Sounds.Menu(Sound(context));
    }

    void RimeGame::StartFlying(GameContext& context, Mode mode)
    {
        BFROST_LOG_INFO(Game, "flight started mode=\"{}\"", NameOf(mode));
        Playing = mode;
        Jet = Flight{StartOf(mode, Run)};
        Run.Restart();
        Elapsed = Ticks::zero();
        IsPaused = false;
        Fx.Open();
        if (mode != Mode::FreeFlight)
        {
            Fx.Countdown = Show::COUNTDOWN_SECONDS;
            Sounds.Play(Sound(context), Chime::Count);
        }

        Trail.Clear(context.World);
        if (mode == Mode::GateRun)
        {
            Markers.ShowRace(context.World, 0);
        }
        else
        {
            Markers.Hide(context.World);
        }

        Battle.Hide(context.World);
        if (mode == Mode::Sortie)
        {
            StartSortie(Combat, Player());
            Battle.Show(context.World, Combat, Player());
        }

        SnapView(context);
    }

    void RimeGame::ReadCommands(GameContext& context)
    {
        bfrost::application::InputActions& input = context.Input;
        const bool isStopped = IsPaused || IsFinished();
        if (isStopped && input.WasPressed(Keys.Confirm))
        {
            BFROST_LOG_INFO(Game, "back to menu from mode=\"{}\"", NameOf(Playing));
            OpenStartScreen(context);
            return;
        }

        if (!IsFinished())
        {
            ReadPauseAndMouse(input);
        }

        if (input.WasPressed(Keys.View))
        {
            ChaseCamera.ToggleCockpit();
            BFROST_LOG_TRACE(Game, "cockpit={}", ChaseCamera.IsCockpit());
        }

        if (input.WasPressed(Keys.Restart))
        {
            StartFlying(context, Playing);
        }
    }

    void RimeGame::ReadPauseAndMouse(bfrost::application::InputActions& input)
    {
        if (input.WasPressed(Keys.Pause) || (!input.IsFocused() && !IsPaused))
        {
            IsPaused = !IsPaused;
            input.SetCursorCaptured(false);
            BFROST_LOG_INFO(Game, "paused={}", IsPaused);
        }
        else if (input.WasPressed(Keys.GrabMouse) && !IsPaused)
        {
            input.SetCursorCaptured(true);
        }
    }

}  // namespace rimerun
