#include "../application/fakeRenderer.h"
#include "editorWindow.h"
#include "panels/sceneView.h"

#include <doctest/doctest.h>

#include <array>
#include <memory>

namespace
{
    using bfrost::f32;
    using bfrost::Transform;
    using bfrost::Vec2;
    using bfrost::Vec3;
    using bfrost::application::DebugPointer;
    using bfrost::application::DebugReport;
    using bfrost::editor::EditorSettings;
    using bfrost::editor::PanelId;
    using bfrost::editor::PictureInput;
    using bfrost::editor::Ray;
    using bfrost::editor::SceneCamera;
    using bfrost::editor::SceneView;
    using bfrost::renderer::Camera;
    using bfrost::world::EntityId;
    using bfrost::world::Shape;
    using bfrost::world::World;

    const Camera GAME{.Position = {0.0F, 0.0F, 20.0F}, .Target = {0.0F, 0.0F, 0.0F}, .Clear = {}};
    const Ray AHEAD{.Origin = {0.0F, 0.0F, 20.0F}, .Direction = {0.0F, 0.0F, -1.0F}};
    const PictureInput OVER{.IsHovered = true, .From = {100.0F, 100.0F}, .Size = {400.0F, 200.0F}};

    EntityId Box(World& world, const Vec3& at, bool isHidden = false)
    {
        const EntityId entity = world.Create();
        world.Add<Transform>(entity, {.Position = at});
        world.Add<Shape>(entity, {.Tint = {}, .IsHidden = isHidden});
        return entity;
    }

    bool IsNear(const Vec3& found, const Vec3& wanted)
    {
        return glm::length(found - wanted) < 0.01F;
    }

    TEST_CASE("SceneCameraStartsWhereTheGameCameraIsAndThenStaysItsOwn")
    {
        SceneCamera camera;
        camera.Follow(GAME);

        camera.Follow({.Position = {5.0F, 5.0F, 5.0F}, .Clear = {}});

        CHECK(IsNear(camera.View().Position, GAME.Position));
        CHECK(IsNear(camera.View().Target, {0.0F, 0.0F, 10.0F}));
    }

    TEST_CASE("SceneCameraFliesAlongItsOwnAxesAndFasterWithShift")
    {
        SceneCamera camera{{.FlySpeed = 10.0F}};
        camera.Follow(GAME);

        camera.Fly({1.0F, 1.0F, 1.0F}, 0.5F, false);
        const Vec3 walked = camera.View().Position;
        camera.Fly({0.0F, 0.0F, -1.0F}, 0.5F, true);

        CHECK(IsNear(walked, {5.0F, 5.0F, 15.0F}));
        CHECK(IsNear(camera.View().Position, {5.0F, 5.0F, 35.0F}));
    }

    TEST_CASE("SceneCameraLooksRightAndNeverPastStraightUp")
    {
        SceneCamera camera{{.LookSpeed = 1.0F}};
        camera.Follow(GAME);

        camera.Look({90.0F, 0.0F});
        const Vec3 turned = camera.View().Target - camera.View().Position;
        camera.Look({0.0F, -1000.0F});
        const Vec3 up = camera.View().Target - camera.View().Position;

        CHECK(IsNear(turned, {10.0F, 0.0F, 0.0F}));
        CHECK(up.y > 9.9F);
        CHECK(up.x > 0.0F);
    }

    TEST_CASE("SceneCameraSpeedStaysInsideItsLimitsUnderTheWheel")
    {
        SceneCamera camera;

        camera.Roll(1000.0F);
        const f32 fastest = camera.Speed();
        camera.Roll(-1000.0F);

        CHECK(fastest == 1000.0F);
        CHECK(static_cast<double>(camera.Speed()) == doctest::Approx(0.1));
    }

    TEST_CASE("PickTakesTheNearestShapeOnTheRay")
    {
        World world;
        Box(world, {0.0F, 0.0F, -5.0F});
        const EntityId near = Box(world, {0.0F, 0.0F, 5.0F});
        Box(world, {9.0F, 0.0F, 8.0F});

        const EntityId picked = bfrost::editor::Pick(world, nullptr, AHEAD);

        CHECK(picked == near);
    }

    TEST_CASE("PickMissesHiddenFlatAndBehind")
    {
        World world;
        Box(world, {0.0F, 0.0F, 0.0F}, true);
        Box(world, {0.0F, 0.0F, 30.0F});
        const EntityId flat = Box(world, {0.0F, 0.0F, 0.0F});
        world.Find<Transform>(flat)->Scale = Vec3{0.0F};

        const EntityId picked = bfrost::editor::Pick(world, nullptr, AHEAD);

        CHECK(picked == EntityId{});
    }

    TEST_CASE("PickTestsAModelByItsTrianglesNotItsBox")
    {
        FakeScreen screen;
        FakeRenderer renderer{screen};
        const bfrost::assets::AssetPack pack;
        bfrost::application::ModelLibrary models{renderer, pack, true};
        const std::array<Vec3, 3> corners{Vec3{-1.0F, -1.0F, 0.0F}, Vec3{1.0F, -1.0F, 0.0F}, Vec3{-1.0F, 1.0F, 0.0F}};
        const std::array<bfrost::Color, 3> tints{};
        World world;
        const EntityId entity = Box(world, {0.0F, 0.0F, 0.0F});
        world.Find<Shape>(entity)->Model = models.Add(corners, tints);

        const EntityId onIt = bfrost::editor::Pick(world, &models, {{-0.5F, -0.5F, 5.0F}, {0.0F, 0.0F, -1.0F}});
        const EntityId beside = bfrost::editor::Pick(world, &models, {{0.5F, 0.5F, 5.0F}, {0.0F, 0.0F, -1.0F}});

        CHECK(onIt == entity);
        CHECK(beside == EntityId{});
    }

    TEST_CASE("RayThroughTheMiddleGoesStraightAhead")
    {
        const Ray ray = bfrost::editor::RayThrough(GAME, {0.5F, 0.5F}, 2.0F);
        const Ray corner = bfrost::editor::RayThrough(GAME, {1.0F, 0.0F}, 2.0F);

        CHECK(IsNear(ray.Direction, {0.0F, 0.0F, -1.0F}));
        CHECK(corner.Direction.x > 0.0F);
        CHECK(corner.Direction.y > 0.0F);
    }

    TEST_CASE("FramingPutsTheSelectionInTheMiddleAndCloser")
    {
        World world;
        const EntityId box = Box(world, {50.0F, 2.0F, 0.0F});
        SceneView view;
        view.Camera().Follow(GAME);

        view.Frame(world, nullptr, box);

        const Camera seen = view.Camera().View();
        CHECK(IsNear({seen.Position.x, seen.Position.y, 0.0F}, {50.0F, 2.0F, 0.0F}));
        CHECK(seen.Position.z > 1.0F);
        CHECK(seen.Position.z < 5.0F);
    }

    TEST_CASE("FramingAStaleOrUnplacedEntityLeavesTheCamera")
    {
        World world;
        const EntityId bare = world.Create();
        SceneView view;
        view.Camera().Follow(GAME);

        view.Frame(world, nullptr, bare);
        view.Frame(world, nullptr, {99, 1});

        CHECK(IsNear(view.Camera().View().Position, GAME.Position));
    }

    TEST_CASE("SceneViewAClickIsAShortPressAndADragIsNot")
    {
        SceneView view;

        view.Steer({.At = {300.0F, 150.0F}, .IsDown = true, .IsAvailable = true}, OVER, 0.016F);
        const std::optional<Vec2> clicked = view.Steer({.At = {300.0F, 150.0F}, .IsAvailable = true}, OVER, 0.016F);
        view.Steer({.At = {300.0F, 150.0F}, .IsDown = true, .IsAvailable = true}, OVER, 0.016F);
        const std::optional<Vec2> dragged = view.Steer({.At = {350.0F, 150.0F}, .IsAvailable = true}, OVER, 0.016F);

        REQUIRE(clicked.has_value());
        CHECK(static_cast<double>(clicked.value_or(Vec2{0.0F}).x) == doctest::Approx(0.5));
        CHECK(static_cast<double>(clicked.value_or(Vec2{0.0F}).y) == doctest::Approx(0.25));
        CHECK_FALSE(dragged.has_value());
    }

    TEST_CASE("SceneViewFliesOnlyWhileARightDragThatBeganOnThePicture")
    {
        SceneView view{{.FlySpeed = 10.0F}};
        view.Camera().Follow(GAME);
        const DebugPointer held{.IsAvailable = true, .IsLookDown = true, .Fly = {0.0F, 0.0F, 1.0F}};

        view.Steer(held, {.IsHovered = false}, 0.5F);
        view.Steer(held, OVER, 0.5F);
        const Vec3 outside = view.Camera().View().Position;
        view.Steer({.IsAvailable = true}, OVER, 0.5F);
        view.Steer(held, OVER, 0.5F);

        CHECK(IsNear(outside, GAME.Position));
        CHECK(IsNear(view.Camera().View().Position, {0.0F, 0.0F, 15.0F}));
    }

    struct Editor
    {
        explicit Editor(const EditorSettings& settings) : Window(bfrost::editor::MakeEditor(settings)) {}

        FakeScreen Screen;
        FakeRenderer Renderer{Screen};
        World Entities;
        std::unique_ptr<bfrost::editor::Editor> Window;
        DebugReport Report{.FrameSeconds = 0.016F, .Screen = {1280.0F, 720.0F}};

        void Draw(const DebugPointer& pointer = {})
        {
            const std::optional<Camera> view = Window->ViewCamera(GAME);
            const Camera shown = view.value_or(GAME);
            Report.Camera = shown.Position;
            Report.CameraTarget = shown.Target;
            Window->Draw(Entities, Report, 1, pointer, Renderer);
        }

        void Settle()
        {
            for (int frame = 0; frame < 8; ++frame)
            {
                Draw();
            }
        }

        void Click(Vec2 at)
        {
            for (int frame = 0; frame < 3; ++frame)
            {
                Draw({.At = at, .IsAvailable = true});
            }

            Draw({.At = at, .IsDown = true, .IsAvailable = true});
            Draw({.At = at, .IsAvailable = true});
            Draw({.At = at, .IsAvailable = true});
        }
    };

    EditorSettings SceneInFront()
    {
        EditorSettings settings;
        settings.Layout.Front = {PanelId::Console, PanelId::Scene};
        return settings;
    }

    TEST_CASE("EditorWindowWithTheGameTabInFrontLeavesTheGameCamera")
    {
        Editor editor{EditorSettings{}};
        editor.Settle();

        const std::optional<Camera> view = editor.Window->ViewCamera(GAME);

        CHECK_FALSE(view.has_value());
        CHECK_FALSE(editor.Window->IsTyping());
    }

    TEST_CASE("EditorWindowWithTheSceneTabInFrontDrawsWithItsOwnCameraAndKeepsTheKeys")
    {
        Editor editor{SceneInFront()};
        editor.Settle();

        const std::optional<Camera> view = editor.Window->ViewCamera(GAME);

        CHECK(view.has_value());
        CHECK(editor.Window->IsTyping());
    }

    TEST_CASE("EditorWindowClickInTheSceneSelectsTheShapeUnderItAndAClickBesideClears")
    {
        Editor editor{SceneInFront()};
        const EntityId box = Box(editor.Entities, {0.0F, 0.0F, 15.0F});
        editor.Settle();
        const bfrost::Extent2 size = editor.Window->PictureSize({1280.0F, 720.0F});
        const Vec2 middle{280.0F + static_cast<f32>(size.Width) * 0.5F, 150.0F + static_cast<f32>(size.Height) * 0.4F};

        EntityId picked;
        for (f32 y = middle.y - 40.0F; y < middle.y + 120.0F && picked != box; y += 10.0F)
        {
            editor.Click({middle.x, y});
            picked = editor.Window->Selected();
        }

        editor.Click({320.0F, middle.y});

        CHECK(picked == box);
        CHECK(editor.Window->Selected() == EntityId{});
    }

    TEST_CASE("EditorWindowFrameSelectionBringsTheSceneForwardAndMovesTheCamera")
    {
        Editor editor{EditorSettings{}};
        Box(editor.Entities, {50.0F, 0.0F, 0.0F});
        editor.Settle();
        editor.Window->Run(bfrost::editor::Command::SelectNext);
        editor.Draw();

        editor.Window->Run(bfrost::editor::Command::FrameSelection);
        editor.Settle();

        const std::optional<Camera> view = editor.Window->ViewCamera(GAME);
        REQUIRE(view.has_value());
        CHECK(static_cast<double>(view.value_or(GAME).Position.x) == doctest::Approx(50.0));
    }
}  // namespace
