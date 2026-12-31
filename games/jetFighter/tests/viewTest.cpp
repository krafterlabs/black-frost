#include "bindings.h"
#include "flight/flight.h"
#include "flight/terrain.h"
#include "view/chaseCamera.h"
#include "view/kit.h"
#include "view/models.h"
#include "view/vapourTrail.h"

#include <doctest/doctest.h>
#include <testing/fakeWindow.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace
{
    using bfrost::f32;
    using bfrost::platform::Button;
    using rimerun::Controls;
    using rimerun::Flight;
    using rimerun::Pose;
    using rimerun::Terrain;

    constexpr f32 STEP = 1.0F / 60.0F;
    const Pose HIGH{{0.0F, 600.0F, 0.0F}, 0.0F, 0.0F};

    Controls Read(FakeWindowState& state, bool isCaptured = false)
    {
        FakeWindow window{state};
        bfrost::application::InputActions input;
        rimerun::Bindings keys;
        keys.Bind(input);
        input.SetCursorCaptured(isCaptured);
        input.Read(window);
        input.Read(window);
        return keys.Read(input);
    }

    bfrost::u32 VisiblePieces(bfrost::world::World& world)
    {
        bfrost::u32 visible = 0;
        world.Each<bfrost::Transform, bfrost::world::Shape>(
            [&visible](bfrost::world::EntityId, const bfrost::Transform& transform, const bfrost::world::Shape&)
            { visible += transform.Scale.x > 0.0F ? 1U : 0U; });

        return visible;
    }

    f32 WidestPiece(bfrost::world::World& world)
    {
        f32 widest = 0.0F;
        world.Each<bfrost::Transform, bfrost::world::Shape>(
            [&widest](bfrost::world::EntityId, const bfrost::Transform& transform, const bfrost::world::Shape&)
            { widest = std::max(widest, transform.Scale.x); });

        return widest;
    }

    bfrost::u32 PiecesAfter(const Controls& controls)
    {
        const Terrain terrain{1};
        bfrost::world::World world;
        rimerun::VapourTrail trail;
        Flight jet{HIGH};
        trail.Start(world);
        for (int frame = 0; frame < 60; ++frame)
        {
            jet.Step(controls, terrain, STEP);
            trail.Update(world, jet, STEP);
        }

        return VisiblePieces(world);
    }

    void CheckModel(const rimerun::Model& model)
    {
        CHECK_FALSE(model.Corners.empty());
        CHECK(model.Corners.size() % 3 == 0);
        CHECK(model.Tints.size() == model.Corners.size());
        CHECK(std::ranges::all_of(
            model.Corners, [](const bfrost::Vec3& corner)
            { return std::isfinite(corner.x) && std::isfinite(corner.y) && std::isfinite(corner.z); }));
    }

    TEST_CASE("BindingsEachKeyPairDrivesItsControl")
    {
        FakeWindowState state;
        state.Down = {Button::D, Button::W, Button::E, Button::LeftShift, Button::Space};

        const Controls controls = Read(state);

        CHECK(controls.Turn == 1.0F);
        CHECK(controls.Climb == 1.0F);
        CHECK(controls.Roll == 1.0F);
        CHECK(controls.IsBoosting);
        CHECK(controls.IsBraking);
    }

    TEST_CASE("BindingsArrowKeysAndOppositeKeys")
    {
        FakeWindowState state;
        state.Down = {Button::Left, Button::Down, Button::Q};

        const Controls controls = Read(state);

        CHECK(controls.Turn == -1.0F);
        CHECK(controls.Climb == -1.0F);
        CHECK(controls.Roll == -1.0F);
        CHECK_FALSE(controls.IsBoosting);
    }

    TEST_CASE("BindingsMouseAimsOnlyWithACapturedCursor")
    {
        FakeWindowState state;
        state.Mouse = {3.0F, -2.0F};

        const Controls free = Read(state, false);
        const Controls captured = Read(state, true);

        CHECK(free.Aim == bfrost::Vec2{0.0F, 0.0F});
        CHECK(captured.Aim == bfrost::Vec2{3.0F, -2.0F});
    }

    TEST_CASE("BindingsSecondKeyboardKeysDriveTheirControls")
    {
        FakeWindowState state;
        state.Down = {Button::Right, Button::Up, Button::RightShift};

        const Controls controls = Read(state);

        CHECK(controls.Turn == 1.0F);
        CHECK(controls.Climb == 1.0F);
        CHECK(controls.IsBoosting);
    }

    TEST_CASE("BindingsFirstKeysTheOtherWayDriveTheirControls")
    {
        FakeWindowState state;
        state.Down = {Button::A, Button::S};

        const Controls controls = Read(state);

        CHECK(controls.Turn == -1.0F);
        CHECK(controls.Climb == -1.0F);
    }

    TEST_CASE("BindingsEachCommandButtonPressesItsAction")
    {
        using rimerun::Bindings;
        constexpr std::array<std::pair<Button, bfrost::application::ActionId Bindings::*>, 6> commands{
            {{Button::C, &Bindings::View},
             {Button::R, &Bindings::Restart},
             {Button::P, &Bindings::Pause},
             {Button::Escape, &Bindings::Pause},
             {Button::MouseLeft, &Bindings::GrabMouse},
             {Button::Space, &Bindings::Brake}}};

        const bool isEachPressed = std::ranges::all_of(commands,
                                                       [](const auto& command)
                                                       {
                                                           FakeWindowState state;
                                                           FakeWindow window{state};
                                                           bfrost::application::InputActions input;
                                                           Bindings keys;
                                                           keys.Bind(input);
                                                           state.Down = {command.first};
                                                           input.Read(window);
                                                           return input.WasPressed(keys.*command.second);
                                                       });

        CHECK(isEachPressed);
    }

    TEST_CASE("ChaseCameraStaysBehindAndAboveTheJet")
    {
        const Terrain terrain{1};
        const Flight jet{HIGH};
        rimerun::ChaseCamera camera;
        bfrost::renderer::Camera view;

        camera.Update(view, jet, terrain, 0.0F);

        CHECK(view.Position.z > jet.Now().Position.z);
        CHECK(view.Position.y > jet.Now().Position.y);
        CHECK(view.Target.z < jet.Now().Position.z);
    }

    TEST_CASE("ChaseCameraInTheCockpitSitsOnTheJet")
    {
        const Terrain terrain{1};
        const Flight jet{HIGH};
        rimerun::ChaseCamera camera;
        bfrost::renderer::Camera view;

        camera.ToggleCockpit();
        camera.Update(view, jet, terrain, STEP);

        CHECK(camera.IsCockpit());
        CHECK(glm::length(view.Position - jet.Now().Position) < 6.0F);
    }

    TEST_CASE("ChaseCameraLeavingTheCockpitIsAlreadyBehindTheJet")
    {
        const Terrain terrain{1};
        const Flight jet{{{0.0F, 600.0F, 0.0F}, 1.5707963F, 0.0F}};
        rimerun::ChaseCamera camera;
        bfrost::renderer::Camera view;
        camera.ToggleCockpit();
        camera.Update(view, jet, terrain, STEP);

        camera.ToggleCockpit();
        camera.Update(view, jet, terrain, STEP);

        CHECK(view.Position.x < -15.0F);
    }

    TEST_CASE("ChaseCameraSnappedWhileBoostingKeepsTheWideView")
    {
        const Terrain terrain{1};
        Flight jet{HIGH};
        jet.Step({.IsBoosting = true}, terrain, STEP);
        rimerun::ChaseCamera camera;
        bfrost::renderer::Camera view;

        camera.Update(view, jet, terrain, 0.0F);

        CHECK(view.FieldOfView == 76.0F);
    }

    TEST_CASE("ChaseCameraWidensTheViewOnBoost")
    {
        const Terrain terrain{1};
        Flight jet{HIGH};
        rimerun::ChaseCamera camera;
        bfrost::renderer::Camera view;
        camera.Update(view, jet, terrain, 0.0F);
        const f32 cruise = view.FieldOfView;

        for (int frame = 0; frame < 60; ++frame)
        {
            jet.Step({.IsBoosting = true}, terrain, STEP);
            camera.Update(view, jet, terrain, STEP);
        }

        CHECK(view.FieldOfView > cruise + 8.0F);
    }

    TEST_CASE("ChaseCameraNeverGoesUnderTheGround")
    {
        const Terrain terrain{1};
        const Flight jet{{{900.0F, 0.0F, -400.0F}, 0.0F, 0.0F}};
        rimerun::ChaseCamera camera;
        bfrost::renderer::Camera view;

        camera.Update(view, jet, terrain, 0.0F);

        CHECK(view.Position.y > terrain.Surface(view.Position.x, view.Position.z));
    }

    TEST_CASE("VapourTrailShowsOnlyOnBoostAndHardTurns")
    {
        const Controls level{};

        const bfrost::u32 calm = PiecesAfter(level);
        const bfrost::u32 boosting = PiecesAfter({.IsBoosting = true});
        const bfrost::u32 turning = PiecesAfter({.Turn = 1.0F});

        CHECK(calm == 0);
        CHECK(boosting > 0);
        CHECK(turning > 0);
    }

    TEST_CASE("VapourTrailBoostingAtSlowFramesKeepsTheTrail")
    {
        const Terrain terrain{1};
        bfrost::world::World world;
        rimerun::VapourTrail trail;
        Flight jet{HIGH};
        trail.Start(world);

        for (int frame = 0; frame < 20; ++frame)
        {
            jet.Step({.IsBoosting = true}, terrain, 0.1F);
            trail.Update(world, jet, 0.1F);
        }

        CHECK(VisiblePieces(world) > 0);
    }

    TEST_CASE("VapourTrailFadesByTimeNotByFrames")
    {
        const Terrain terrain{1};
        bfrost::world::World world;
        rimerun::VapourTrail trail;
        Flight jet{HIGH};
        trail.Start(world);
        for (int frame = 0; frame < 2; ++frame)
        {
            jet.Step({.IsBoosting = true}, terrain, STEP);
            trail.Update(world, jet, STEP);
        }

        trail.Update(world, jet, 2.0F * STEP);

        CHECK(std::abs(WidestPiece(world) - 0.05F * 0.86F * 0.86F) < 0.0001F);
    }

    TEST_CASE("ModelsAreWholeTrianglesWithATintForEveryCorner")
    {
        const Terrain terrain{1};

        const rimerun::Model land = rimerun::LandModel(terrain, {});
        const rimerun::Model water = rimerun::WaterModel();
        const rimerun::Model flame = rimerun::FlameModel();

        CheckModel(land);
        CheckModel(water);
        CheckModel(flame);
    }

    TEST_CASE("TerrainSurfaceIsNeverBelowTheSea")
    {
        const Terrain terrain{1};
        bool isAbove = true;

        for (int column = -16; column <= 16; ++column)
        {
            for (int row = -16; row <= 16; ++row)
            {
                const f32 x = static_cast<f32>(column) * 200.0F;
                const f32 z = static_cast<f32>(row) * 200.0F;
                const f32 surface = terrain.Surface(x, z);
                isAbove = isAbove && surface >= rimerun::SEA_LEVEL && surface >= terrain.Height(x, z);
            }
        }

        CHECK(isAbove);
    }

    TEST_CASE("FlightRestartGoesBackToTheStartWithAFullMeter")
    {
        const Terrain terrain{1};
        Flight flight{HIGH};
        for (int frame = 0; frame < 120; ++frame)
        {
            flight.Step({.Turn = 1.0F, .IsBoosting = true}, terrain, STEP);
        }

        flight.Restart();

        CHECK(flight.Now().Position == HIGH.Position);
        CHECK(flight.Now().Heading == 0.0F);
        CHECK(flight.Boost() == 1.0F);
        CHECK(flight.Speed() == rimerun::CRUISE_SPEED);
    }

    TEST_CASE("FlightRollInputBanksWithoutTurning")
    {
        const Terrain terrain{1};
        Flight flight{HIGH};

        for (int frame = 0; frame < 60; ++frame)
        {
            flight.Step({.Roll = 1.0F}, terrain, STEP);
        }

        CHECK((flight.Attitude() * bfrost::Vec3{1.0F, 0.0F, 0.0F}).y < -0.5F);
        CHECK(flight.Now().Heading == 0.0F);
    }

    TEST_CASE("FlightStepOfNoTimeChangesNothing")
    {
        const Terrain terrain{1};
        Flight flight{HIGH};

        flight.Step({.Turn = 1.0F}, terrain, 0.0F);

        CHECK(flight.Now().Position == HIGH.Position);
        CHECK(flight.Now().Heading == 0.0F);
    }
}  // namespace
