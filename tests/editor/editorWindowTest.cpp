#include "../application/fakeRenderer.h"

#include <application/editorWindow.h>

#include <doctest/doctest.h>

#include <memory>

namespace
{
    using bfrost::f32;
    using bfrost::application::DebugPointer;
    using bfrost::application::EditorWindow;

    const bfrost::Vec2 SCREEN{1280.0F, 720.0F};

    struct Editor
    {
        FakeScreen Screen;
        FakeRenderer Renderer{Screen};
        bfrost::world::World World;
        std::unique_ptr<EditorWindow> Window = EditorWindow::Create();

        bool Draw(const DebugPointer& pointer)
        {
            return Window->Draw(World, 1, pointer, SCREEN, 0.016F, Renderer);
        }

        bool Hover(bfrost::Vec2 at)
        {
            const DebugPointer pointer{.At = at, .IsAvailable = true};
            Draw(pointer);
            Draw(pointer);
            return Draw(pointer);
        }

        void Click(bfrost::Vec2 at)
        {
            Hover(at);
            Draw({.At = at, .IsDown = true, .IsAvailable = true});
            Draw({.At = at, .IsAvailable = true});
        }

        void ClickDownTheList()
        {
            for (f32 y = 20.0F; y < 120.0F && !World.IsAlive(Window->Selected()); y += 8.0F)
            {
                Click({40.0F, y});
            }
        }
    };

    TEST_CASE("EditorWindowLeavesTheGamePictureTheSpaceBetweenThePanels")
    {
        const Editor editor;

        const bfrost::Extent2 size = editor.Window->PictureSize(SCREEN);

        CHECK(size.Width == 796);
        CHECK(size.Height == 536);
    }

    TEST_CASE("EditorWindowSmallerThanItsPanelsStillAsksForAPicture")
    {
        const Editor editor;

        const bfrost::Extent2 size = editor.Window->PictureSize({10.0F, 10.0F});

        CHECK(size.Width == 1);
        CHECK(size.Height == 1);
    }

    TEST_CASE("EditorWindowClickOnAnEntitySelectsIt")
    {
        Editor editor;
        const bfrost::world::EntityId entity = editor.World.Create();
        editor.World.Add<bfrost::Transform>(entity, {});

        editor.ClickDownTheList();

        CHECK(editor.Window->Selected() == entity);
    }

    TEST_CASE("EditorWindowWithNothingClickedSelectsNothing")
    {
        Editor editor;
        editor.World.Create();

        editor.Draw({});

        CHECK(editor.Window->Selected() == bfrost::world::EntityId{});
    }

    TEST_CASE("EditorWindowPanelsTakeThePointerAndTheGamePictureDoesNot")
    {
        Editor editor;

        const bool isTakenOnPanel = editor.Hover({40.0F, 300.0F});
        const bool isTakenOnPicture = editor.Hover({600.0F, 260.0F});

        CHECK(isTakenOnPanel);
        CHECK_FALSE(isTakenOnPicture);
    }
}  // namespace
