#include "fakeAudio.h"
#include "fakeRenderer.h"
#include "fakeWindow.h"

#include <application/application.h>

#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <utility>

namespace
{
    using bfrost::f32;
    using bfrost::u32;

    struct Seen
    {
        FakeWindowState WindowState;
        FakeScreen Screen;
        FakeMixer Mixer;
        u32 Updates = 0;
        u32 Draws = 0;
        bool IsPaused = false;
        bool WantsCursor = false;
        u32 Frames = 1;
        bfrost::application::DebugPointer Pointer;
    };

    class CountingGame final : public bfrost::application::Game
    {
    public:
        explicit CountingGame(Seen& seen) : Record(seen) {}

        void OnStart(bfrost::application::GameContext& context) override
        {
            context.Input.SetCursorCaptured(Record.WantsCursor);
        }

        void OnUpdate(bfrost::application::GameContext&, f32) override
        {
            ++Record.Updates;
        }

    private:
        Seen& Record;
    };

    class PausingEditor final : public bfrost::application::EditorWindow
    {
    public:
        explicit PausingEditor(Seen& seen) : Record(seen) {}

        bfrost::Extent2 PictureSize(bfrost::Vec2) const override
        {
            return {640, 360};
        }

        bool IsTyping() const override
        {
            return false;
        }

        std::optional<f32> UpdateSeconds(f32 elapsed) override
        {
            return Record.IsPaused ? std::nullopt : std::optional<f32>{elapsed};
        }

        bool Draw(bfrost::world::World&, const bfrost::application::DebugReport&, u32,
                  const bfrost::application::DebugPointer& pointer, bfrost::renderer::Renderer&) override
        {
            ++Record.Draws;
            Record.Pointer = pointer;
            return false;
        }

    private:
        Seen& Record;
    };

    void RunFrames(Seen& seen)
    {
        bfrost::application::Services services{.Window = std::make_unique<FakeWindow>(seen.WindowState),
                                               .Renderer = std::make_unique<FakeRenderer>(seen.Screen),
                                               .Audio = std::make_unique<FakeAudio>(seen.Mixer),
                                               .Assets = {},
                                               .Editor = std::make_unique<PausingEditor>(seen)};
        bfrost::application::Application application(std::move(services), std::make_unique<CountingGame>(seen));
        for (u32 frame = 0; frame < seen.Frames; ++frame)
        {
            application.Frame();
        }
    }

    TEST_CASE("ApplicationWithAPausedEditorDrawsButDoesNotUpdateTheGame")
    {
        Seen seen;
        seen.IsPaused = true;

        RunFrames(seen);

        CHECK(seen.Updates == 0);
        CHECK(seen.Draws == 1);
    }

    TEST_CASE("ApplicationWithAPausedEditorHoldsTheSound")
    {
        Seen seen;
        seen.IsPaused = true;
        seen.Frames = 3;

        RunFrames(seen);

        CHECK(seen.Mixer.Updates == 0);
    }

    TEST_CASE("ApplicationWithAPausedEditorGivesTheCursorBack")
    {
        Seen seen;
        seen.IsPaused = true;
        seen.WantsCursor = true;
        seen.Frames = 2;

        RunFrames(seen);

        CHECK_FALSE(seen.WindowState.IsMouseCaptured);
    }

    TEST_CASE("ApplicationTellsTheEditorWhichEditingKeysAreDown")
    {
        using bfrost::platform::Button;
        Seen seen;
        seen.WindowState.Down = {Button::LeftSuper, Button::RightShift, Button::Z, Button::Period};

        RunFrames(seen);

        CHECK(seen.Pointer.IsCommandDown);
        CHECK(seen.Pointer.IsShiftDown);
        CHECK(seen.Pointer.IsUndoDown);
        CHECK(seen.Pointer.IsPauseDown);
    }
}  // namespace
