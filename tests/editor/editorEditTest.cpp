#include "../application/fakeRenderer.h"
#include "editorWindow.h"
#include "entityEdit.h"

#include <doctest/doctest.h>

#include <limits>
#include <memory>
#include <string>

namespace
{
    using bfrost::Transform;
    using bfrost::Vec3;
    using bfrost::application::DebugPointer;
    using bfrost::editor::Command;
    using bfrost::world::EntityId;
    using bfrost::world::Name;
    using bfrost::world::Shape;
    using bfrost::world::World;

    struct Editor
    {
    public:
        Editor() : Window(bfrost::editor::MakeEditor()) {}

        void Draw(const DebugPointer& pointer = {})
        {
            Window->Draw(Scene,
                         {.FrameSeconds = 0.016F, .Screen = {1280.0F, 720.0F}, .CameraTarget = {1.0F, 2.0F, 3.0F}}, 1,
                         pointer, Renderer);
        }

        void Run(Command command)
        {
            Window->Run(command);
            Draw();
        }

        void Undo()
        {
            Draw({.IsAvailable = true, .IsCommandDown = true, .IsUndoDown = true});
            Draw({});
        }

        void Drag(bfrost::Vec2 at, bfrost::f32 across)
        {
            const DebugPointer over{.At = at, .IsAvailable = true};
            Draw(over);
            Draw(over);
            Draw({.At = at, .IsDown = true, .IsAvailable = true});
            Draw({.At = {at.x + across, at.y}, .IsDown = true, .IsAvailable = true});
            Draw({.At = {at.x + across, at.y}, .IsAvailable = true});
            Draw({});
        }

        FakeScreen Screen;
        FakeRenderer Renderer{Screen};
        World Scene;
        std::unique_ptr<bfrost::editor::Editor> Window;
    };

    TEST_CASE("CreatedEntityIsAVisibleNamedBoxAtThePlaceAskedFor")
    {
        World world;

        const EntityId entity = bfrost::editor::CreateEntity(world, {1.0F, 2.0F, 3.0F});

        REQUIRE(world.Find<Transform>(entity) != nullptr);
        REQUIRE(world.Find<Shape>(entity) != nullptr);
        CHECK(world.Find<Transform>(entity)->Position == Vec3{1.0F, 2.0F, 3.0F});
        CHECK(world.Find<Shape>(entity)->Model.Index == 0);
        CHECK_FALSE(world.Find<Shape>(entity)->IsHidden);
        CHECK(world.Find<Name>(entity)->Text == "New entity");
    }

    TEST_CASE("DuplicateCopiesTheComponentsAndAStaleIdCopiesNothing")
    {
        World world;
        const EntityId jet = world.Create();
        world.Add<Name>(jet, {"Jet"});
        world.Add<Transform>(jet, {.Position = {4.0F, 0.0F, 0.0F}});

        const EntityId copy = bfrost::editor::DuplicateEntity(world, jet);
        world.Destroy(jet);
        const EntityId none = bfrost::editor::DuplicateEntity(world, jet);

        CHECK(world.Find<Name>(copy)->Text == "Jet copy");
        CHECK(world.Find<Transform>(copy)->Position.x == 4.0F);
        CHECK(world.Find<Shape>(copy) == nullptr);
        CHECK(none == EntityId{});
        CHECK(world.Size() == 1);
    }

    TEST_CASE("ANumberThatIsNotFiniteOrTooLargeIsNotKept")
    {
        const bfrost::f32 usual = bfrost::editor::Sane(5.0F, 1.0F);
        const bfrost::f32 broken = bfrost::editor::Sane(std::numeric_limits<bfrost::f32>::quiet_NaN(), 1.0F);
        const bfrost::f32 endless = bfrost::editor::Sane(std::numeric_limits<bfrost::f32>::infinity(), 1.0F);
        const bfrost::f32 huge = bfrost::editor::Sane(1.0e30F, 1.0F);

        CHECK(usual == 5.0F);
        CHECK(broken == 1.0F);
        CHECK(endless == 1.0F);
        CHECK(huge == bfrost::editor::VALUE_LIMIT);
    }

    TEST_CASE("MenuCreatesSelectsDuplicatesAndDeletesItsOwnEntities")
    {
        Editor editor;

        editor.Run(Command::CreateEntity);
        const EntityId made = editor.Window->Selected();
        editor.Run(Command::DuplicateEntity);
        const EntityId copy = editor.Window->Selected();
        editor.Run(Command::DeleteEntity);

        CHECK(editor.Scene.IsAlive(made));
        CHECK(editor.Scene.Find<Transform>(made)->Position == Vec3{1.0F, 2.0F, 3.0F});
        CHECK_FALSE(copy == made);
        CHECK_FALSE(editor.Scene.IsAlive(copy));
        CHECK(editor.Scene.Size() == 1);
    }

    TEST_CASE("MenuNeverDeletesAnEntityTheGameMade")
    {
        Editor editor;
        const EntityId jet = editor.Scene.Create();

        editor.Run(Command::SelectNext);
        editor.Run(Command::DeleteEntity);

        CHECK(editor.Scene.IsAlive(jet));
    }

    TEST_CASE("MenuHidesAndShowsTheSelectedShape")
    {
        Editor editor;
        editor.Run(Command::CreateEntity);
        const EntityId made = editor.Window->Selected();

        editor.Run(Command::ToggleVisibility);
        const bool isHidden = editor.Scene.Find<Shape>(made)->IsHidden;
        editor.Run(Command::ToggleVisibility);

        CHECK(isHidden);
        CHECK_FALSE(editor.Scene.Find<Shape>(made)->IsHidden);
    }

    TEST_CASE("UndoTakesBackAMenuEdit")
    {
        Editor editor;
        editor.Run(Command::CreateEntity);
        const EntityId made = editor.Window->Selected();
        editor.Run(Command::ToggleVisibility);

        editor.Run(Command::Undo);
        const bool isShownAgain = !editor.Scene.Find<Shape>(made)->IsHidden;
        editor.Run(Command::Redo);

        CHECK(isShownAgain);
        CHECK(editor.Scene.Find<Shape>(made)->IsHidden);
    }

    TEST_CASE("MenuPausesStepsAndPlaysTheGame")
    {
        Editor editor;

        editor.Run(Command::Pause);
        const bool isStopped = !editor.Window->UpdateSeconds(0.016F).has_value();
        editor.Run(Command::Step);
        const bool isStepped = editor.Window->UpdateSeconds(0.016F).has_value();
        editor.Run(Command::Play);

        CHECK(isStopped);
        CHECK(isStepped);
        CHECK(editor.Window->UpdateSeconds(0.016F).has_value());
    }

    TEST_CASE("DraggingAPropertyNumberChangesTheTransform")
    {
        Editor editor;
        editor.Run(Command::CreateEntity);
        const EntityId made = editor.Window->Selected();
        bool isMoved = false;

        for (bfrost::f32 y = 320.0F; y < 620.0F && !isMoved; y += 6.0F)
        {
            editor.Drag({130.0F, y}, 40.0F);
            const Transform& transform = *editor.Scene.Find<Transform>(made);
            isMoved = transform.Position.x > 1.0F;
        }

        editor.Undo();

        CHECK(isMoved);
        CHECK(editor.Scene.Find<Transform>(made)->Position == Vec3{1.0F, 2.0F, 3.0F});
    }

    TEST_CASE("ClickingTheEyeInTheHierarchyHidesTheEntity")
    {
        Editor editor;
        const EntityId jet = editor.Scene.Create();
        editor.Scene.Add<Shape>(jet, {});
        bool isHidden = false;

        for (bfrost::f32 y = 100.0F; y < 240.0F && !isHidden; y += 6.0F)
        {
            editor.Drag({262.0F, y}, 0.0F);
            isHidden = editor.Scene.Find<Shape>(jet)->IsHidden;
        }

        editor.Undo();

        CHECK(isHidden);
        CHECK_FALSE(editor.Scene.Find<Shape>(jet)->IsHidden);
    }
}  // namespace
