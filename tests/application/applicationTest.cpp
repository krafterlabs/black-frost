#include "../assets/meshPack.h"
#include "fakeAudio.h"
#include "fakeRenderer.h"
#include "fakeWindow.h"

#include <application/application.h>
#include <base/diagnostics/log.h>

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace
{
    using bfrost::f32;
    using bfrost::u32;

    struct Seen
    {
        FakeWindowState WindowState;
        FakeScreen Screen;
        u32 Starts = 0;
        u32 Updates = 0;
        u32 Huds = 0;
        FakeMixer Mixer;
        bool IsPressed = false;
        bool WantsCursor = false;
        bfrost::Vec2 Mouse{0.0F, 0.0F};
        f32 Seconds = 0.0F;
        f32 MoveX = 0.0F;
        std::string_view FontName;
    };

    class SpyGame final : public bfrost::application::Game
    {
    public:
        explicit SpyGame(Seen& seen) : Record(seen) {}

        void OnStart(bfrost::application::GameContext& context) override
        {
            ++Record.Starts;
            Move = context.Input.AddAxis({{bfrost::platform::Button::Left, bfrost::platform::Button::Right}});
            const bfrost::world::EntityId box = context.World.Create();
            context.World.Add<bfrost::Transform>(box, {});
            context.World.Add<bfrost::world::Shape>(box, {});
            const bfrost::world::EntityId jet = context.World.Create();
            context.World.Add<bfrost::Transform>(jet, {});
            context.World.Add<bfrost::world::Shape>(jet, {.Model = context.Models.Find("jet")});
            const bfrost::world::EntityId hidden = context.World.Create();
            context.World.Add<bfrost::Transform>(hidden, {});
            context.World.Add<bfrost::world::Shape>(hidden, {.IsHidden = true});
        }

        void OnUpdate(bfrost::application::GameContext& context, f32 seconds) override
        {
            ++Record.Updates;
            Record.Seconds = seconds;
            Record.MoveX = context.Input.Axis(Move);
            Record.IsPressed = context.Input.WasPressed(Move);
            Record.Mouse = context.Input.MouseDelta();
            context.Input.SetCursorCaptured(Record.WantsCursor);
        }

        bfrost::renderer::GameShaders Shaders() const override
        {
            return {.SurfaceCode = "surface", .BackgroundCode = nullptr, .Values = {}};
        }

        std::string_view Font() const override
        {
            return Record.FontName;
        }

        void OnDrawHud(bfrost::application::Hud& hud) override
        {
            hud.Text(bfrost::application::Anchor::TopLeft, {1.0F, 1.0F}, 1.0F, "hud", {});
        }

        void OnDrawOverlay(bfrost::application::GameContext&) override
        {
            ++Record.Huds;
        }

    private:
        Seen& Record;
        bfrost::application::ActionId Move;
    };

    bfrost::application::Services MakeServices(Seen& seen)
    {
        return {.Window = std::make_unique<FakeWindow>(seen.WindowState),
                .Renderer = std::make_unique<FakeRenderer>(seen.Screen),
                .Audio = std::make_unique<FakeAudio>(seen.Mixer),
                .Assets = bfrost::assets::AssetPack::LoadFromMemory(bfrost::testing::MeshPack())};
    }

    bfrost::application::Application MakeApplication(Seen& seen)
    {
        return {MakeServices(seen), std::make_unique<SpyGame>(seen)};
    }

    TEST_CASE("ApplicationFrameFeedsTheAudioOnce")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        const bfrost::u32 before = seen.Mixer.Updates;

        const bool keepRunning = application.Frame();

        CHECK(keepRunning);
        CHECK(seen.Mixer.Updates == before + 1);
    }

    TEST_CASE("ApplicationCreatedWithANamedFontGivesItToTheRenderer")
    {
        Seen seen;
        seen.FontName = "jet.mesh";
        const std::size_t packedBytes = 52;

        const bfrost::application::Application application = MakeApplication(seen);

        CHECK(seen.Screen.FontBytes == packedBytes);
    }

    TEST_CASE("ApplicationCreatedWithNoFontKeepsTheBuiltInOne")
    {
        Seen seen;

        const bfrost::application::Application application = MakeApplication(seen);

        CHECK(seen.Screen.FontBytes == 0);
    }

    TEST_CASE("ApplicationCreatedStartsTheGameOnce")
    {
        Seen seen;

        const bfrost::application::Application application = MakeApplication(seen);

        CHECK(seen.Starts == 1);
        CHECK(seen.Updates == 0);
    }

    TEST_CASE("ApplicationFrameUpdatesOnceWithTheElapsedTimeAndDrawsEachShape")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.WindowState.Microseconds += 20'000;

        const bool keepRunning = application.Frame();

        CHECK(keepRunning);
        CHECK(seen.Updates == 1);
        CHECK(seen.Seconds == doctest::Approx(0.02));
        CHECK(seen.Screen.Boxes == 1);
    }

    TEST_CASE("ApplicationFrameAfterALongPauseGivesAtMostTheLimit")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.WindowState.Microseconds += 2'000'000;

        const bool keepRunning = application.Frame();

        CHECK(keepRunning);
        CHECK(seen.Updates == 1);
        CHECK(seen.Seconds == doctest::Approx(0.1));
    }

    TEST_CASE("ApplicationFrameAfterTheWindowClosedStopsWithoutDrawing")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.WindowState.IsOpen = false;

        const bool keepRunning = application.Frame();

        CHECK_FALSE(keepRunning);
        CHECK(seen.Screen.Boxes == 0);
    }

    TEST_CASE("ApplicationFrameWithRightKeyHeldMovesRight")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.WindowState.Down = {bfrost::platform::Button::Right};
        seen.WindowState.Microseconds += 20'000;

        const bool keepRunning = application.Frame();

        CHECK(keepRunning);
        CHECK(seen.MoveX == 1.0F);
    }

    TEST_CASE("ApplicationSecondFrameGivesOnlyTheTimeSinceTheFirst")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.WindowState.Microseconds += 20'000;
        REQUIRE(application.Frame());
        seen.WindowState.Microseconds += 10'000;

        const bool keepRunning = application.Frame();

        CHECK(keepRunning);
        CHECK(seen.Updates == 2);
        CHECK(seen.Seconds == doctest::Approx(0.01));
    }

    TEST_CASE("ApplicationFrameWithoutElapsedTimeGivesZero")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);

        const bool keepRunning = application.Frame();

        CHECK(keepRunning);
        CHECK(seen.Updates == 1);
        CHECK(seen.Seconds == 0.0F);
    }

    TEST_CASE("ApplicationFrameWithAKeyStillHeldIsNotPressedAgain")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.WindowState.Down = {bfrost::platform::Button::Right};
        REQUIRE(application.Frame());
        REQUIRE(seen.IsPressed);

        const bool keepRunning = application.Frame();

        CHECK(keepRunning);
        CHECK_FALSE(seen.IsPressed);
        CHECK(seen.MoveX == 1.0F);
    }

    TEST_CASE("ApplicationFrameGivesTheGameTheMouseAndCapturesAndReleasesTheCursor")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.WindowState.Mouse = {3.0F, -2.0F};
        seen.WantsCursor = true;
        REQUIRE(application.Frame());
        REQUIRE(application.Frame());
        REQUIRE(application.Frame());
        const bool wasCaptured = seen.WindowState.IsMouseCaptured;
        seen.WantsCursor = false;

        const bool keepRunning = application.Frame() && application.Frame();

        CHECK(keepRunning);
        CHECK(seen.Mouse.x == 3.0F);
        CHECK(seen.Mouse.y == -2.0F);
        CHECK(wasCaptured);
        CHECK_FALSE(seen.WindowState.IsMouseCaptured);
    }

    TEST_CASE("ApplicationFrameThatCapturesTheCursorReportsNoMouseJump")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.WindowState.Mouse = {600.0F, 400.0F};
        seen.WantsCursor = true;
        REQUIRE(application.Frame());

        const bool keepRunning = application.Frame();

        CHECK(keepRunning);
        CHECK(seen.Mouse.x == 0.0F);
        CHECK(seen.Mouse.y == 0.0F);
    }

    TEST_CASE("ApplicationFrameDrawsBoxesAndNamedModelsButNotHiddenShapes")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);

        const bool keepRunning = application.Frame();

        CHECK(keepRunning);
        CHECK(seen.Screen.Boxes == 1);
        CHECK(seen.Screen.Meshes == 1);
        CHECK(seen.Huds == 1);
        CHECK(seen.Screen.Texts == std::vector<std::string>{"hud"});
    }

    struct EditorSeen
    {
        u32 Picture = 0;
        u32 Entities = 0;
        bool IsDrawnOverThePicture = false;
        bool IsTyping = false;
        std::u32string Typed;
        bfrost::application::EditorRequests Requests;
    };

    class SpyEditor final : public bfrost::application::EditorWindow
    {
    public:
        SpyEditor(Seen& seen, EditorSeen& editor) : Screen(seen.Screen), Record(editor) {}

        bfrost::Extent2 PictureSize(bfrost::Vec2) const override
        {
            return {640, 360};
        }

        bool IsTyping() const override
        {
            return Record.IsTyping;
        }

        bfrost::application::EditorRequests TakeRequests() override
        {
            return Record.Requests;
        }

        bool Draw(bfrost::world::World& world, const bfrost::application::DebugReport&, u32 picture,
                  const bfrost::application::DebugPointer& pointer, bfrost::renderer::Renderer&) override
        {
            Record.Picture = picture;
            Record.Entities = world.Size();
            Record.IsDrawnOverThePicture = Screen.IsInPicture;
            Record.Typed = pointer.Typed;
            return false;
        }

    private:
        FakeScreen& Screen;
        EditorSeen& Record;
    };

    TEST_CASE("ApplicationCopiesAndQuitsWhenTheEditorAsks")
    {
        Seen seen;
        EditorSeen editor;
        editor.Requests = {.IsQuitting = true, .Clipboard = "Jet", .Volume = 0.25F};
        bfrost::application::Services services{.Window = std::make_unique<FakeWindow>(seen.WindowState),
                                               .Renderer = std::make_unique<FakeRenderer>(seen.Screen),
                                               .Audio = std::make_unique<FakeAudio>(seen.Mixer),
                                               .Assets = {},
                                               .Editor = std::make_unique<SpyEditor>(seen, editor)};
        bfrost::application::Application application(std::move(services), std::make_unique<SpyGame>(seen));

        const bool keepRunning = application.Frame();

        CHECK_FALSE(keepRunning);
        CHECK(seen.WindowState.Clipboard == "Jet");
        CHECK(seen.Mixer.Volume == 0.25F);
    }

    TEST_CASE("ApplicationGivesTheEditorTheTypedText")
    {
        Seen seen;
        EditorSeen editor;
        seen.WindowState.Typed = U"jet";
        bfrost::application::Services services{.Window = std::make_unique<FakeWindow>(seen.WindowState),
                                               .Renderer = std::make_unique<FakeRenderer>(seen.Screen),
                                               .Audio = std::make_unique<FakeAudio>(seen.Mixer),
                                               .Assets = {},
                                               .Editor = std::make_unique<SpyEditor>(seen, editor)};
        bfrost::application::Application application(std::move(services), std::make_unique<SpyGame>(seen));

        application.Frame();

        CHECK(editor.Typed == U"jet");
    }

    TEST_CASE("ApplicationWithAnEditorDrawsTheGameIntoAPictureAndGivesItToTheEditor")
    {
        Seen seen;
        EditorSeen editor;
        bfrost::application::Services services{.Window = std::make_unique<FakeWindow>(seen.WindowState),
                                               .Renderer = std::make_unique<FakeRenderer>(seen.Screen),
                                               .Audio = std::make_unique<FakeAudio>(seen.Mixer),
                                               .Assets = {},
                                               .Editor = std::make_unique<SpyEditor>(seen, editor)};
        bfrost::application::Application application(std::move(services), std::make_unique<SpyGame>(seen));

        const bool keepRunning = application.Frame();

        CHECK(keepRunning);
        CHECK(seen.Screen.Picture.Width == 640);
        CHECK(seen.Screen.BoxesInPicture == 2);
        CHECK(editor.Picture == 7);
        CHECK(editor.Entities == 3);
        CHECK_FALSE(editor.IsDrawnOverThePicture);
    }

    TEST_CASE("ApplicationCreatedGivesTheRendererTheGameShaders")
    {
        Seen seen;

        const bfrost::application::Application application = MakeApplication(seen);

        CHECK(seen.Screen.HasShaders);
    }

    void OpenEmptyLog(const char* path)
    {
        std::filesystem::remove(path);
        REQUIRE(bfrost::Log::Instance().OpenFile(path));
    }

    std::size_t Count(const char* path, std::string_view text)
    {
        std::ifstream file(path);
        const std::string written{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        std::size_t count = 0;
        for (std::size_t at = written.find(text); at != std::string::npos; at = written.find(text, at + 1))
        {
            ++count;
        }

        return count;
    }

    TEST_CASE("ApplicationCreatedLogsThatTheGameStarted")
    {
        Seen seen;
        OpenEmptyLog("logs/started.log");

        const bfrost::application::Application application = MakeApplication(seen);

        CHECK(Count("logs/started.log", "game started load_ms=0 entities=3 screen=1280x720") == 1);
    }

    TEST_CASE("ApplicationFramesWithNothingNewLogNothing")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        OpenEmptyLog("logs/steady.log");
        seen.WindowState.Microseconds += 16'000;

        application.Frame();

        CHECK(Count("logs/steady.log", "[bfrost::engine]") == 0);
    }

    TEST_CASE("ApplicationFrameAfterFocusSizeAndCursorChangeLogsEachOnce")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        OpenEmptyLog("logs/changes.log");
        seen.WindowState.IsFocused = false;
        seen.Screen.Size = {800.0F, 600.0F};
        seen.WantsCursor = true;

        application.Frame();
        application.Frame();

        CHECK(Count("logs/changes.log", "focus=false") == 1);
        CHECK(Count("logs/changes.log", "screen resized width=800 height=600") == 1);
        CHECK(Count("logs/changes.log", "cursor captured=true") == 1);
    }

    TEST_CASE("ApplicationSlowFramesAreLoggedAtMostOnceASecond")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        OpenEmptyLog("logs/slow.log");

        for (int frame = 0; frame < 6; ++frame)
        {
            seen.WindowState.Microseconds += 250'000;
            application.Frame();
        }

        CHECK(Count("logs/slow.log", "slow frame ms=250") == 2);
    }

    TEST_CASE("ApplicationDestroyedLogsHowTheRunWent")
    {
        Seen seen;
        OpenEmptyLog("logs/ended.log");

        {
            bfrost::application::Application application = MakeApplication(seen);
            seen.WindowState.Microseconds += 2'000'000;
            application.Frame();
        }

        CHECK(Count("logs/ended.log", "game ended seconds=2 frames=1 slow_frames=1") == 1);
    }
}  // namespace
