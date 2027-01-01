#include "game/rimeGame.h"

#include "view/falls.h"
#include "view/hud.h"
#include "view/kit.h"
#include "view/shaders.h"

#include <base/diagnostics/log.h>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Transform;
    using bfrost::application::GameContext;
    using bfrost::world::EntityId;
    using bfrost::world::Name;

    namespace
    {
        constexpr f32 STARTED_SECONDS = 2.0F;
    }  // namespace

    bfrost::renderer::GameShaders RimeGame::Shaders() const
    {
        return DawnShaders();
    }

    std::string_view RimeGame::Font() const
    {
        return "Rajdhani-SemiBold.ttf";
    }

    void RimeGame::OnStart(GameContext& context)
    {
        Keys.Bind(context.Input);
        context.World.Add<Name>(AddModel(context, WaterModel()), {"Water"});
        context.World.Add<Name>(AddModel(context, FallsModel(Land)), {"Waterfalls"});
        Body = AddShape(context, context.Models.Find("jet"));
        context.World.Add<Name>(Body, {"Jet"});
        Flame = AddModel(context, FlameModel());
        context.World.Add<Name>(Flame, {"Afterburner flame"});
        Surfaces.Start(context);
        Trail.Start(context.World);
        Sounds.Start(context.Audio);
        Markers.Start(context, Run);
        Battle.Start(context);
        Blow.Start(context);
        Cockpit.Start(context);
        Rival.Start(context);
        View = &context.Camera;
        OpenStartScreen(context);
    }

    void RimeGame::Load(GameContext& context)
    {
        ++Frames;
        if (Frames == 2)
        {
            Parts = LoadKit(context.Assets);
            std::vector<Obstacle> solids;
            Ground.Add(context, LandModel(Land, *Parts, true, &solids), Sight::Near);
            for (const Obstacle& solid : solids)
            {
                Solids.Add(solid);
            }

            BFROST_LOG_INFO(Game, "land loaded solids={}", Solids.Count());
        }
        else if (Frames == LOADING_FRAMES)
        {
            Ground.Add(context, LandModel(Land, *Parts, false), Sight::Far);
            Parts.reset();
            Fx.Open();
            Ground.Show(context.World, context.Camera);
        }
    }

    void RimeGame::OnUpdate(GameContext& context, f32 seconds)
    {
        if (Frames < LOADING_FRAMES)
        {
            Load(context);
            return;
        }

        Update(context, seconds);
        Ground.Show(context.World, context.Camera);
        Cockpit.Show(context.World, Jet, context.Camera, Playing != Mode::StartScreen);
        Rival.Show(context.World, Jet, Playing == Mode::GateRun ? &Run : nullptr);
    }

    void RimeGame::Update(GameContext& context, f32 seconds)
    {
        if (context.Input.WasPressed(Keys.Mute))
        {
            Fx.IsMuted = !Fx.IsMuted;
        }

        Fx.Advance(seconds, static_cast<f32>(Choice), Combat.Score);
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
            Linger(context, seconds);
        }
        else if (IsPaused)
        {
            if (context.Input.WasPressed(Keys.View))
            {
                SnapView(context);
            }

            Sounds.Flying(Sound(context), Jet, true);
        }
        else if (Fx.Countdown > 0.0F)
        {
            CountDown(context, seconds);
        }
        else
        {
            Advance(context, seconds);
        }
    }

    void RimeGame::OnStop(GameContext& context)
    {
        if (Frames >= LOADING_FRAMES)
        {
            OpenStartScreen(context);
            Fx.Advance(STARTED_SECONDS, static_cast<f32>(Choice), 0);
        }
    }

    void RimeGame::OnDrawHud(bfrost::application::Hud& hud)
    {
        if (Frames < LOADING_FRAMES)
        {
            DrawLoading(hud, static_cast<f32>(Frames) / static_cast<f32>(LOADING_FRAMES));
            return;
        }

        if (Playing == Mode::StartScreen)
        {
            DrawStartScreen(hud, Choice, Run.Best(), Fx);
            return;
        }

        const bool isRun = Playing == Mode::GateRun;
        DrawHud(hud, Jet,
                {.Fx = Fx,
                 .Seconds = isRun ? Run.Seconds() : ToSeconds(Elapsed),
                 .IsPaused = IsPaused,
                 .Run = isRun ? &Run : nullptr,
                 .Fight = Playing == Mode::Sortie ? &Combat : nullptr,
                 .View = View,
                 .IsGroundClose = IsHeadingForImpact(Jet, Land)});
    }

    bool RimeGame::IsFinished() const
    {
        const bool isRunOver = Playing == Mode::GateRun && Run.IsFinished();
        return isRunOver || (Playing == Mode::Sortie && Combat.Result != Outcome::Flying);
    }

    Speaker RimeGame::Sound(GameContext& context) const
    {
        return {context.Audio, Fx.IsMuted};
    }

    EntityId RimeGame::AddModel(GameContext& context, const Model& model)
    {
        return AddShape(context, context.Models.Add(model.Corners, model.Tints));
    }

    EntityId RimeGame::AddShape(GameContext& context, bfrost::world::ModelId model)
    {
        const EntityId entity = context.World.Create();
        context.World.Add<Transform>(entity, {});
        context.World.Add<bfrost::world::Shape>(entity, {.Tint = {}, .Model = model});
        return entity;
    }

}  // namespace rimerun
