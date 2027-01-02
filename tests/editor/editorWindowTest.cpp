#include "editorWindow.h"

#include "../application/fakeRenderer.h"
#include "outline.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <format>
#include <memory>
#include <string>

namespace
{
    using bfrost::f32;
    using bfrost::application::DebugPointer;
    using bfrost::application::DebugReport;
    using bfrost::editor::EditorSettings;
    using bfrost::editor::Theme;
    using bfrost::world::EntityId;
    using bfrost::world::Name;

    const bfrost::Vec2 SCREEN{1280.0F, 720.0F};

    struct Editor
    {
        explicit Editor(const EditorSettings& settings = {}) : Window(bfrost::editor::MakeEditor(settings)) {}

        FakeScreen Screen;
        FakeRenderer Renderer{Screen};
        bfrost::world::World World;
        std::unique_ptr<bfrost::editor::Editor> Window;
        DebugReport Report{.FrameSeconds = 0.016F, .Screen = SCREEN};

        bool Draw(const DebugPointer& pointer)
        {
            return Window->Draw(World, Report, 1, pointer, Renderer);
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
            for (f32 y = 20.0F; y < 420.0F && !World.IsAlive(Window->Selected()); y += 6.0F)
            {
                Click({60.0F, y});
            }
        }

        void Search(std::u32string_view text)
        {
            for (int frame = 0; frame < 8; ++frame)
            {
                Draw({});
            }

            for (f32 y = 20.0F; y < 220.0F && !Window->IsTyping(); y += 4.0F)
            {
                Click({60.0F, y});
            }

            Draw({.Typed = text});
            for (int frame = 0; frame < 8; ++frame)
            {
                Draw({});
            }
        }

        std::size_t Triangles(const DebugPointer& pointer = {})
        {
            const std::size_t before = Screen.Indices;
            Draw(pointer);
            return Screen.Indices - before;
        }

        bool IsShowingTheFigures()
        {
            Report.BuildSeconds = 0.0F;
            Draw({});
            const std::size_t without = Triangles();
            Report.BuildSeconds = 1000.0F;
            Draw({});
            return Triangles() > without;
        }

        EntityId Named(const std::string& name)
        {
            const EntityId entity = World.Create();
            World.Add<Name>(entity, {name});
            return entity;
        }
    };

    TEST_CASE("EditorWindowPictureFillsTheViewportPanel")
    {
        Editor editor;
        editor.Draw({});
        editor.Draw({});
        editor.Draw({});

        const bfrost::Extent2 size = editor.Window->PictureSize(SCREEN);

        CHECK(size.Width > 960);
        CHECK(size.Width < 1010);
        CHECK(size.Height > 320);
        CHECK(size.Height < 360);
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
        Editor editor{{.Layout = {.LeftWidth = 0.4F}}};

        const bool isTaken = editor.Hover({400.0F, 250.0F});

        CHECK(isTaken);
    }

    bool IsPainted(const FakeScreen& screen, bfrost::Color color)
    {
        return std::ranges::any_of(screen.Tints, [&](bfrost::Color tint)
                                   { return tint.R == color.R && tint.G == color.G && tint.B == color.B; });
    }

    TEST_CASE("EditorWindowFirstDrawUploadsItsFontAndDrawsTriangles")
    {
        Editor editor;

        editor.Draw({});
        editor.Draw({});

        CHECK(editor.Screen.PixelUploads >= 1);
        CHECK(editor.Screen.Indices % 3 == 0);
        CHECK(editor.Screen.Indices > 0);
    }

    TEST_CASE("EditorWindowDarkThemePaintsNearBlackPanels")
    {
        Editor editor;

        editor.Draw({});
        editor.Draw({});

        CHECK(IsPainted(editor.Screen, {23, 26, 31}));
        CHECK_FALSE(IsPainted(editor.Screen, {245, 245, 245}));
    }

    TEST_CASE("EditorWindowLightThemePaintsLightPanels")
    {
        Editor editor{{.Colours = Theme::Light}};

        editor.Draw({});
        editor.Draw({});

        CHECK(IsPainted(editor.Screen, {245, 245, 245}));
    }

    TEST_CASE("EditorWindowAtDoubleScaleHasAMenuBarTwiceAsTall")
    {
        Editor usual;
        Editor doubled{{.UiScale = 2.0F}};

        usual.Draw({});
        usual.Draw({});
        doubled.Draw({});
        doubled.Draw({});

        CHECK(doubled.Window->PictureSize(SCREEN).Height < usual.Window->PictureSize(SCREEN).Height);
    }

    TEST_CASE("EditorWindowStatisticsTabShowsTheFramesFigures")
    {
        Editor editor;
        editor.Draw({});
        editor.Draw({});
        const bool isShownAtFirst = editor.IsShowingTheFigures();

        bool isShown = false;
        for (f32 x = 1270.0F; x > 700.0F && !isShown; x -= 6.0F)
        {
            editor.Click({x, 500.0F});
            isShown = editor.IsShowingTheFigures();
        }

        CHECK_FALSE(isShownAtFirst);
        CHECK(isShown);
    }

    TEST_CASE("EditorSettingsComeFromTheFile")
    {
        bfrost::Config file;
        file.LoadText("[layout]\nleftWidth = 0.3\nhierarchyHeight = 0.5\nbottomHeight = 0.2\nconsoleWidth = 0.5\n"
                      "[text]\nfontSize = 18\n[log]\nlines = 40\n[look]\nuiScale = 2\ntheme = light\n");

        const EditorSettings settings = bfrost::editor::ReadEditorSettings(file);

        CHECK(settings.Layout.LeftWidth == 0.3F);
        CHECK(settings.Layout.HierarchyHeight == 0.5F);
        CHECK(settings.Layout.BottomHeight == 0.2F);
        CHECK(settings.Layout.ConsoleWidth == 0.5F);
        CHECK(settings.FontSize == 18.0F);
        CHECK(settings.LogLines == 40);
        CHECK(settings.UiScale == 2.0F);
        CHECK(settings.Colours == Theme::Light);
    }

    TEST_CASE("EditorSettingsOutOfRangeAreBroughtInside")
    {
        bfrost::Config file;
        file.LoadText("[layout]\nleftWidth = 3\nbottomHeight = -1\n[text]\nfontSize = wide\n[log]\nlines = "
                      "0\n[look]\nuiScale = 99\ntheme = neon\n");

        const EditorSettings settings = bfrost::editor::ReadEditorSettings(file);

        CHECK(settings.Layout.LeftWidth == 0.4F);
        CHECK(settings.Layout.BottomHeight == 0.1F);
        CHECK(settings.FontSize == 13.0F);
        CHECK(settings.LogLines == 1);
        CHECK(settings.UiScale == 4.0F);
        CHECK(settings.Colours == Theme::Dark);
    }

    TEST_CASE("OutlineNamesAnUnnamedEntityByItsIndex")
    {
        bfrost::world::World world;
        const EntityId entity = world.Create();

        const std::string name = bfrost::editor::NameOf(world, entity);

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

        const auto rows = bfrost::editor::OutlineOf(editor.World, "");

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

        const auto found = bfrost::editor::OutlineOf(editor.World, "COCK");
        const auto none = bfrost::editor::OutlineOf(editor.World, "boat");

        REQUIRE(found.size() == 1);
        CHECK(found[0].Entries.front().Name == "Cockpit");
        CHECK(none.empty());
    }

    const DebugPointer PAUSE_KEYS{.IsAvailable = true, .IsCommandDown = true, .IsPauseDown = true};
    const DebugPointer UNDO_KEYS{.IsAvailable = true, .IsCommandDown = true, .IsUndoDown = true};
    const DebugPointer REDO_KEYS{.IsAvailable = true, .IsCommandDown = true, .IsShiftDown = true, .IsUndoDown = true};

    bool Updates(Editor& editor)
    {
        return editor.Window->UpdateSeconds(0.016F).has_value();
    }

    EntityId Box(Editor& editor)
    {
        const EntityId box = editor.World.Create();
        editor.World.Add<bfrost::Transform>(box, {});
        editor.World.Add<bfrost::world::Shape>(box, {});
        return box;
    }

    bool HideByClicking(Editor& editor, EntityId box)
    {
        editor.ClickDownTheList();
        const bfrost::world::Shape* shape = editor.World.Find<bfrost::world::Shape>(box);
        for (f32 y = 380.0F; y < 480.0F && !shape->IsHidden; y += 4.0F)
        {
            editor.Click({225.0F, y});
        }

        return shape->IsHidden;
    }

    TEST_CASE("EditorPauseKeysStopAndRestartTheGame")
    {
        Editor editor;
        editor.Window->Run(bfrost::editor::Command::Play);
        editor.Draw({});

        editor.Draw(PAUSE_KEYS);
        const bool isStopped = !Updates(editor);
        editor.Draw({});
        editor.Draw(PAUSE_KEYS);

        CHECK(isStopped);
        CHECK(Updates(editor));
    }

    TEST_CASE("EditorHeldPauseKeysToggleOnce")
    {
        Editor editor;
        editor.Window->Run(bfrost::editor::Command::Play);
        editor.Draw({});

        editor.Draw(PAUSE_KEYS);
        editor.Draw(PAUSE_KEYS);

        CHECK_FALSE(Updates(editor));
    }

    TEST_CASE("EditorKeepsTheKeyboardFromTheGameWhileTheCommandKeyIsHeld")
    {
        Editor editor;

        editor.Draw({.IsCommandDown = true});

        CHECK(editor.Window->IsTyping());
    }

    TEST_CASE("EditorStepButtonAsksForOneUpdateWhilePaused")
    {
        Editor editor;
        editor.Window->Run(bfrost::editor::Command::Play);
        editor.Draw({});
        editor.Draw(PAUSE_KEYS);
        const bool isStopped = !Updates(editor);

        bool isOneStep = false;
        for (f32 x = 600.0F; x < 800.0F && !isOneStep; x += 8.0F)
        {
            editor.Click({x, 53.0F});
            if (Updates(editor))
            {
                isOneStep = !Updates(editor);
                if (!isOneStep)
                {
                    editor.Draw({});
                    editor.Draw(PAUSE_KEYS);
                }
            }
        }

        CHECK(isStopped);
        CHECK(isOneStep);
    }

    TEST_CASE("EditorSettingsReadHowFarUndoGoes")
    {
        bfrost::Config file;
        CHECK(file.LoadText("[edit]\nundoSteps = 0\n"));

        const EditorSettings settings = bfrost::editor::ReadEditorSettings(file);

        CHECK(settings.UndoSteps == 1);
    }

    TEST_CASE("EditorUndoAndRedoKeysTakeAnEditBackAndForth")
    {
        Editor editor;
        const EntityId box = Box(editor);
        const bool wasHidden = HideByClicking(editor, box);

        editor.Draw(UNDO_KEYS);
        const bool isUndone = !editor.World.Find<bfrost::world::Shape>(box)->IsHidden;
        editor.Draw({});
        editor.Draw(REDO_KEYS);

        CHECK(wasHidden);
        CHECK(isUndone);
        CHECK(editor.World.Find<bfrost::world::Shape>(box)->IsHidden);
    }
}  // namespace
