#include "jetFighter.h"

#include "bindings.h"
#include "flight/flight.h"
#include "race/race.h"
#include "view/chaseCamera.h"
#include "view/gateMarkers.h"
#include "view/hud.h"
#include "view/models.h"
#include "view/shaders.h"
#include "view/sounds.h"
#include "view/vapourTrail.h"

#include <engine.h>

#include <cmath>
#include <memory>

namespace rimerun
{
    namespace
    {
        using bfrost::f32;
        using bfrost::Transform;
        using bfrost::Vec3;
        using bfrost::application::GameContext;
        using bfrost::world::EntityId;

        constexpr bfrost::u32 SEED = 1;
        const Pose START{{Terrain::ChannelCentre(1200.0F), 70.0F, 1200.0F}, 0.0F, 0.0F};

        enum class Mode : bfrost::u8
        {
            StartScreen,
            GateRun,
            FreeFlight
        };

        Pose RunStart(const Race& race)
        {
            const Vec3 to = race.Gates().front().Centre - START.Position;
            return {START.Position, std::atan2(to.x, -to.z), 0.0F};
        }

        class JetFighter final : public bfrost::application::Game
        {
        public:
            bfrost::renderer::GameShaders Shaders() const override
            {
                return DawnShaders();
            }

            void OnStart(GameContext& context) override
            {
                Keys.Bind(context.Input);
                AddModel(context, LandModel(Land));
                AddModel(context, WaterModel());
                Body = AddShape(context, context.Models.Find("jet"));
                Flame = AddModel(context, FlameModel());
                Trail.Start(context.World);
                Engine = context.Audio.Add(EngineSamples(), SOUND_RATE);
                Crash = context.Audio.Add(CrashSamples(), SOUND_RATE);
                Markers.Start(context, Run);
                OpenStartScreen(context);
            }

            void OnUpdate(GameContext& context, f32 seconds) override
            {
                if (Playing == Mode::StartScreen)
                {
                    UpdateStartScreen(context, seconds);
                    return;
                }

                ReadCommands(context);
                if (Playing == Mode::StartScreen)
                {
                    return;
                }

                if (IsFinished())
                {
                    HumEngine(context);
                    return;
                }

                if (IsPaused)
                {
                    if (context.Input.WasPressed(Keys.View))
                    {
                        SnapView(context);
                    }

                    HumEngine(context);
                    return;
                }

                const bool wasCrashed = Jet.IsCrashed();
                const Vec3 from = Jet.Now().Position;
                Fly(Keys.Read(context.Input), seconds);
                if (Playing == Mode::GateRun)
                {
                    Run.Step(wasCrashed ? Jet.Now().Position : from, Jet.Now().Position, ToTicks(seconds));
                    Markers.ShowRace(context.World, Run.Passed());
                }

                if (Jet.IsCrashed() && !wasCrashed)
                {
                    context.Audio.Play(Crash);
                }

                HumEngine(context);
                ShowJet(context);
                Trail.Update(context.World, Jet, seconds);
                if (!Jet.IsCrashed())
                {
                    ChaseCamera.Update(context.Camera, Jet, Land, seconds);
                }
            }

            void OnDrawHud(bfrost::application::Hud& hud) override
            {
                if (Playing == Mode::StartScreen)
                {
                    DrawStartScreen(hud, Choice);
                    return;
                }

                const bool isRun = Playing == Mode::GateRun;
                DrawHud(hud, Jet,
                        {.Seconds = isRun ? Run.Seconds() : ToSeconds(Elapsed),
                         .IsPaused = IsPaused,
                         .Run = isRun ? &Run : nullptr});
            }

        private:
            bool IsFinished() const
            {
                return Playing == Mode::GateRun && Run.IsFinished();
            }

            void OpenStartScreen(GameContext& context)
            {
                Playing = Mode::StartScreen;
                IsPaused = false;
                Drifted = 0.0F;
                context.Input.SetCursorCaptured(false);
                context.World.Find<bfrost::world::Shape>(Body)->IsHidden = true;
                context.World.Find<Transform>(Flame)->Scale = Vec3{0.0F};
                Trail.Clear(context.World);
                Markers.ShowAll(context.World);
                DriftAlongValley(context.Camera, Drifted);
                context.Audio.Loop(Engine, 0.0F, 1.0F);
            }

            void UpdateStartScreen(GameContext& context, f32 seconds)
            {
                if (context.Input.WasPressed(Keys.Climb))
                {
                    Choice = context.Input.Axis(Keys.Climb) > 0.0F ? 0U : 1U;
                }

                if (context.Input.WasPressed(Keys.Confirm))
                {
                    StartFlying(context, Choice == 0U ? Mode::GateRun : Mode::FreeFlight);
                    return;
                }

                Drifted += seconds;
                DriftAlongValley(context.Camera, Drifted);
                context.Audio.Loop(Engine, 0.0F, 1.0F);
            }

            void StartFlying(GameContext& context, Mode mode)
            {
                Playing = mode;
                Jet = Flight{mode == Mode::GateRun ? RunStart(Run) : START};
                Run.Restart();
                Elapsed = Ticks::zero();
                IsPaused = false;
                Trail.Clear(context.World);
                if (mode == Mode::GateRun)
                {
                    Markers.ShowRace(context.World, 0);
                }
                else
                {
                    Markers.Hide(context.World);
                }

                SnapView(context);
                BFROST_LOG_INFO(Game, "started gateRun={}", mode == Mode::GateRun);
            }

            void ReadCommands(GameContext& context)
            {
                bfrost::application::InputActions& input = context.Input;
                const bool isStopped = IsPaused || IsFinished();
                if (isStopped && input.WasPressed(Keys.Confirm))
                {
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
                }

                if (input.WasPressed(Keys.Restart))
                {
                    StartFlying(context, Playing);
                }
            }

            void ReadPauseAndMouse(bfrost::application::InputActions& input)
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

            void HumEngine(GameContext& context) const
            {
                const bool isSilent = IsPaused || Jet.IsCrashed() || IsFinished();
                const f32 volume = Jet.IsBoosting() ? 0.9F : 0.5F;
                context.Audio.Loop(Engine, isSilent ? 0.0F : volume, Jet.Speed() / CRUISE_SPEED);
            }

            void SnapView(GameContext& context)
            {
                ShowJet(context);
                ChaseCamera.Update(context.Camera, Jet, Land, 0.0F);
            }

            void Fly(const Controls& controls, f32 seconds)
            {
                const bool wasCrashed = Jet.IsCrashed();
                Elapsed += ToTicks(seconds);
                Jet.Step(controls, Land, seconds);
                if (Jet.IsCrashed() && !wasCrashed)
                {
                    BFROST_LOG_INFO(Game, "crashed seconds={:.0f}", ToSeconds(Elapsed));
                }
            }

            void ShowJet(GameContext& context)
            {
                const Transform pose{Jet.Now().Position, Jet.Attitude(), Vec3{1.0F}};
                const bool isShown = !ChaseCamera.IsCockpit() && !Jet.IsCrashed();
                const f32 flicker = 0.85F + 0.15F * std::sin(ToSeconds(Elapsed) * 47.0F);

                *context.World.Find<Transform>(Body) = pose;
                context.World.Find<bfrost::world::Shape>(Body)->IsHidden = !isShown;

                Transform& flame = *context.World.Find<Transform>(Flame);
                flame = pose;
                flame.Scale = Vec3{isShown && Jet.IsBoosting() ? 1.0F : 0.0F};
                flame.Scale.z *= flicker;
            }

            static EntityId AddModel(GameContext& context, const Model& model)
            {
                return AddShape(context, {context.Renderer.AddMesh(model.Corners, model.Tints)});
            }

            static EntityId AddShape(GameContext& context, bfrost::world::ModelId model)
            {
                const EntityId entity = context.World.Create();
                context.World.Add<Transform>(entity, {});
                context.World.Add<bfrost::world::Shape>(entity, {.Tint = {}, .Model = model});
                return entity;
            }

        private:
            Terrain Land{SEED};
            Flight Jet{START};
            Race Run;
            GateMarkers Markers;
            Bindings Keys;
            rimerun::ChaseCamera ChaseCamera;
            VapourTrail Trail;
            EntityId Body;
            EntityId Flame;
            bfrost::u32 Engine = 0;
            bfrost::u32 Crash = 0;
            Ticks Elapsed{0};
            f32 Drifted = 0.0F;
            bfrost::u32 Choice = 0;
            Mode Playing = Mode::StartScreen;
            bool IsPaused = false;
        };
    }  // namespace

    std::unique_ptr<bfrost::application::Game> CreateJetFighter()
    {
        return std::make_unique<JetFighter>();
    }

}  // namespace rimerun
