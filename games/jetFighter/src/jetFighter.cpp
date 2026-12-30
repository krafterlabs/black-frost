#include "jetFighter.h"

#include "bindings.h"
#include "flight/flight.h"
#include "view/chaseCamera.h"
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
                ShowJet(context);
                ChaseCamera.Update(context.Camera, Jet, Land, 0.0F);
            }

            void OnUpdate(GameContext& context, f32 seconds) override
            {
                ReadCommands(context);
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
                Fly(Keys.Read(context.Input), seconds);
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
                DrawHud(hud, Jet, {.Seconds = ToSeconds(Elapsed), .IsPaused = IsPaused});
            }

        private:
            void ReadCommands(GameContext& context)
            {
                bfrost::application::InputActions& input = context.Input;
                if (input.WasPressed(Keys.Pause) || (input.HasLostFocus() && !IsPaused))
                {
                    IsPaused = !IsPaused;
                    input.SetCursorCaptured(false);
                    BFROST_LOG_INFO(Game, "paused={}", IsPaused);
                }
                else if (input.WasPressed(Keys.GrabMouse) && !IsPaused)
                {
                    input.SetCursorCaptured(true);
                }

                if (input.WasPressed(Keys.View))
                {
                    ChaseCamera.ToggleCockpit();
                }

                if (input.WasPressed(Keys.Restart))
                {
                    Jet.Restart();
                    Elapsed = Ticks::zero();
                    IsPaused = false;
                    SnapView(context);
                    BFROST_LOG_INFO(Game, "restarted");
                }
            }

            void HumEngine(GameContext& context) const
            {
                const bool isSilent = IsPaused || Jet.IsCrashed();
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
            Bindings Keys;
            rimerun::ChaseCamera ChaseCamera;
            VapourTrail Trail;
            EntityId Body;
            EntityId Flame;
            bfrost::u32 Engine = 0;
            bfrost::u32 Crash = 0;
            Ticks Elapsed{0};
            bool IsPaused = false;
        };
    }  // namespace

    std::unique_ptr<bfrost::application::Game> CreateJetFighter()
    {
        return std::make_unique<JetFighter>();
    }

}  // namespace rimerun
