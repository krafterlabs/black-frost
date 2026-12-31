#pragma once

#include "bindings.h"
#include "combat/sortie.h"
#include "flight/flight.h"
#include "race/race.h"
#include "view/chaseCamera.h"
#include "view/cockpitView.h"
#include "view/combatView.h"
#include "view/gameAudio.h"
#include "view/gateMarkers.h"
#include "view/ghostView.h"
#include "view/landTiles.h"
#include "view/models.h"
#include "view/show.h"
#include "view/surfaces.h"
#include "view/vapourTrail.h"

#include <engine.h>

#include <array>

namespace rimerun
{

    enum class Mode : bfrost::u8
    {
        StartScreen,
        GateRun,
        FreeFlight,
        Sortie
    };

    constexpr std::string_view NameOf(Mode mode)
    {
        switch (mode)
        {
        case Mode::StartScreen:
            return "start screen";
        case Mode::GateRun:
            return "gate race";
        case Mode::FreeFlight:
            return "free flight";
        case Mode::Sortie:
            return "sortie";
        }

        return "unknown";
    }

    const Pose START_POSE{{Terrain::ChannelCentre(1200.0F), 70.0F, 1200.0F}, 0.0F, 0.0F};

    class RimeGame final : public bfrost::application::Game
    {
    public:
        bfrost::renderer::GameShaders Shaders() const override;
        std::string_view Font() const override;
        void OnStart(bfrost::application::GameContext& context) override;
        void OnUpdate(bfrost::application::GameContext& context, bfrost::f32 seconds) override;
        void OnDrawHud(bfrost::application::Hud& hud) override;

    private:
        bool IsFinished() const;
        void Update(bfrost::application::GameContext& context, bfrost::f32 seconds);
        Speaker Sound(bfrost::application::GameContext& context) const;
        static bfrost::world::EntityId AddModel(bfrost::application::GameContext& context, const Model& model);
        static bfrost::world::EntityId AddShape(bfrost::application::GameContext& context,
                                                bfrost::world::ModelId model);
        void OpenStartScreen(bfrost::application::GameContext& context);
        void UpdateStartScreen(bfrost::application::GameContext& context, bfrost::f32 seconds);
        void StartFlying(bfrost::application::GameContext& context, Mode mode);
        void ReadCommands(bfrost::application::GameContext& context);
        void ReadPauseAndMouse(bfrost::application::InputActions& input);
        void Advance(bfrost::application::GameContext& context, bfrost::f32 seconds);
        void PassGates(bfrost::application::GameContext& context, bfrost::Vec3 from, bfrost::f32 seconds);
        void Finish(bfrost::application::GameContext& context);
        void Linger(bfrost::application::GameContext& context, bfrost::f32 seconds);
        void CountDown(bfrost::application::GameContext& context, bfrost::f32 seconds);
        Aircraft Player() const;
        void Fight(bfrost::application::GameContext& context, bool hasJustCrashed, bfrost::f32 seconds);
        void SnapView(bfrost::application::GameContext& context);
        void Fly(const Controls& controls, bfrost::f32 seconds);
        void ShowJet(bfrost::application::GameContext& context);

    private:
        Terrain Land{1};
        Flight Jet{START_POSE};
        Race Run;
        GateMarkers Markers;
        rimerun::Sortie Combat;
        CombatView Battle;
        GameAudio Sounds;
        Show Fx;
        Bindings Keys;
        rimerun::ChaseCamera ChaseCamera;
        VapourTrail Trail;
        ControlSurfaces Surfaces;
        LandTiles Ground;
        CockpitView Cockpit;
        GhostView Rival;
        bfrost::world::EntityId Body;
        bfrost::world::EntityId Flame;
        Ticks Elapsed{0};
        bfrost::f32 Drifted = 0.0F;
        bfrost::u32 Choice = 0;
        Mode Playing = Mode::StartScreen;
        bool IsPaused = false;
    };

}  // namespace rimerun
