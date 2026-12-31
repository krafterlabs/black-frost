#include "../application/fakeRenderer.h"

#include <application/editorWindow.h>
#include <application/outline.h>

#include <doctest/doctest.h>

#include <format>
#include <memory>
#include <string>

namespace
{
    using bfrost::f32;
    using bfrost::application::DebugPointer;
    using bfrost::application::EditorSettings;
    using bfrost::application::EditorWindow;
    using bfrost::world::EntityId;
    using bfrost::world::Name;

    const bfrost::Vec2 SCREEN{1280.0F, 720.0F};

    struct Editor
    {
        explicit Editor(const EditorSettings& settings = {}) : Window(EditorWindow::Create({}, settings)) {}

        FakeScreen Screen;
        FakeRenderer Renderer{Screen};
        bfrost::world::World World;
        std::unique_ptr<EditorWindow> Window;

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
            Draw({.At = at, .IsAvailable = true});
        }

        void ClickDownTheList()
        {
            for (f32 y = 20.0F; y < 200.0F && !World.IsAlive(Window->Selected()); y += 6.0F)
            {
                Click({60.0F, y});
            }
        }

        void Search(std::u32string_view text)
        {
            for (f32 y = 20.0F; y < 120.0F && !Window->IsTyping(); y += 4.0F)
            {
                Click({60.0F, y});
            }

            Draw({.Typed = text});
            for (int frame = 0; frame < 8; ++frame)
            {
                Draw({});
            }
        }

        EntityId Named(const std::string& name)
        {
            const EntityId entity = World.Create();
            World.Add<Name>(entity, {name});
            return entity;
        }
    };

    TEST_CASE("EditorWindowPictureKeepsTheScreensShapeInsideTheViewport")
    {
        const Editor editor;

        const bfrost::Extent2 size = editor.Window->PictureSize(SCREEN);

        CHECK(size.Width == 934);
        CHECK(size.Height == 525);
    }

    TEST_CASE("EditorWindowWithNoScreenStillAsksForAPicture")
    {
        const Editor editor;

        const bfrost::Extent2 size = editor.Window->PictureSize({0.0F, 0.0F});

        CHECK(size.Width == 1);
        CHECK(size.Height == 1);
    }

    TEST_CASE("EditorWindowClickOnAnEntitySelectsIt")
    {
        Editor editor;
        const EntityId entity = editor.World.Create();
        editor.World.Add<bfrost::Transform>(entity, {});

        editor.ClickDownTheList();

        CHECK(editor.Window->Selected() == entity);
    }

    TEST_CASE("EditorWindowSearchLeavesOnlyTheMatchingEntitiesToClick")
    {
        Editor editor;
        editor.Named("Jet");
        const EntityId gate = editor.Named("Gate");

        editor.Search(U"gat");
        editor.ClickDownTheList();

        CHECK(editor.Window->Selected() == gate);
    }

    TEST_CASE("EditorWindowWithNothingClickedSelectsNothing")
    {
        Editor editor;
        editor.World.Create();

        editor.Draw({});

        CHECK(editor.Window->Selected() == EntityId{});
        CHECK_FALSE(editor.Window->IsTyping());
    }

    TEST_CASE("EditorWindowPanelsTakeThePointerAndTheGamePictureDoesNot")
    {
        Editor editor;

        const bool isTakenOnPanel = editor.Hover({40.0F, 300.0F});
        const bool isTakenOnPicture = editor.Hover({400.0F, 250.0F});

        CHECK(isTakenOnPanel);
        CHECK_FALSE(isTakenOnPicture);
    }

    TEST_CASE("EditorWindowLeftColumnIsAsWideAsTheSettingSays")
    {
        Editor editor{{.LeftWidth = 0.4F}};

        const bool isTaken = editor.Hover({400.0F, 250.0F});

        CHECK(isTaken);
    }

    TEST_CASE("EditorSettingsComeFromTheFile")
    {
        bfrost::Config file;
        file.LoadText("[layout]\nleftWidth = 0.3\nhierarchyHeight = 0.5\nbottomHeight = 0.2\n"
                      "[text]\nfontSize = 18\n[log]\nlines = 40\n");

        const EditorSettings settings = bfrost::application::ReadEditorSettings(file);

        CHECK(settings.LeftWidth == 0.3F);
        CHECK(settings.HierarchyHeight == 0.5F);
        CHECK(settings.BottomHeight == 0.2F);
        CHECK(settings.FontSize == 18.0F);
        CHECK(settings.LogLines == 40);
    }

    TEST_CASE("EditorSettingsOutOfRangeAreBroughtInside")
    {
        bfrost::Config file;
        file.LoadText("[layout]\nleftWidth = 3\nbottomHeight = -1\n[text]\nfontSize = wide\n[log]\nlines = 0\n");

        const EditorSettings settings = bfrost::application::ReadEditorSettings(file);

        CHECK(settings.LeftWidth == 0.4F);
        CHECK(settings.BottomHeight == 0.1F);
        CHECK(settings.FontSize == 15.0F);
        CHECK(settings.LogLines == 1);
    }

    TEST_CASE("OutlineNamesAnUnnamedEntityByItsIndex")
    {
        bfrost::world::World world;
        const EntityId entity = world.Create();

        const std::string name = bfrost::application::NameOf(world, entity);

        CHECK(name == std::format("Entity {}", entity.Index));
    }

    TEST_CASE("OutlineGroupsManyNumberedEntitiesAndLeavesAFewAlone")
    {
        Editor editor;
        editor.Named("Jet");
        for (int number = 1; number <= 8; ++number)
        {
            editor.Named(std::format("Land tile {}", number));
        }

        editor.Named("Gate 1");

        const auto rows = bfrost::application::OutlineOf(editor.World, "");

        REQUIRE(rows.size() == 3);
        CHECK(rows[0].Group.empty());
        CHECK(rows[1].Group == "Land tile");
        CHECK(rows[1].Entries.size() == 8);
        CHECK(rows[2].Entries.front().Name == "Gate 1");
    }

    TEST_CASE("OutlineSearchIgnoresCaseAndFindsNothingForAStranger")
    {
        Editor editor;
        editor.Named("Jet");
        editor.Named("Cockpit");

        const auto found = bfrost::application::OutlineOf(editor.World, "COCK");
        const auto none = bfrost::application::OutlineOf(editor.World, "boat");

        REQUIRE(found.size() == 1);
        CHECK(found[0].Entries.front().Name == "Cockpit");
        CHECK(none.empty());
    }
}  // namespace
