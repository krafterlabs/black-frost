#include "fakeWindow.h"

#include <application/application.h>

#include <doctest/doctest.h>

#include <memory>

namespace {
    using bfrost::f32;
    using bfrost::u32;

    struct Seen {
    public:
        FakeHost Host;
        u32 Boxes = 0;
        u32 Starts = 0;
        u32 Updates = 0;
        f32 Seconds = 0.0F;
        f32 MoveX = 0.0F;
    };

    class FakeRenderer final : public bfrost::renderer::Renderer {
    public:
        explicit FakeRenderer(Seen& seen) : Record(seen) {}

        void BeginFrame(bfrost::Color /*clear*/, const bfrost::renderer::Camera& /*camera*/) override {}

        void DrawBox(const bfrost::Transform& /*transform*/, bfrost::Color /*tint*/) override {
            ++Record.Boxes;
        }

        void EndFrame() override {}

    private:
        Seen& Record;
    };

    class SpyGame final : public bfrost::application::Game {
    public:
        explicit SpyGame(Seen& seen) : Record(seen) {}

        void OnStart(bfrost::application::GameContext& context) override {
            ++Record.Starts;
            Move = context.Input.AddAxis({{{bfrost::platform::Key::Left, bfrost::platform::Key::Right}}, {}, {}});
            const bfrost::scene::EntityId box = context.SceneWorld.Create();
            context.SceneWorld.Add<bfrost::Transform>(box, {});
            context.SceneWorld.Add<bfrost::scene::Shape>(box, {});
        }

        void OnUpdate(bfrost::application::GameContext& context, f32 seconds) override {
            ++Record.Updates;
            Record.Seconds = seconds;
            Record.MoveX = context.Input.Axis(Move);
        }

    private:
        Seen& Record;
        bfrost::application::ActionId Move;
    };

    bfrost::application::Application MakeApplication(Seen& seen) {
        return {std::make_unique<FakeWindow>(seen.Host), std::make_unique<FakeRenderer>(seen),
                std::make_unique<SpyGame>(seen)};
    }

    TEST_CASE("ApplicationCreatedStartsTheGameOnce") {
        // Arrange
        Seen seen;

        // Act
        const bfrost::application::Application application = MakeApplication(seen);

        // Assert
        CHECK(seen.Starts == 1);
        CHECK(seen.Updates == 0);
    }

    TEST_CASE("ApplicationFrameUpdatesOnceWithTheElapsedTimeAndDrawsEachShape") {
        // Arrange
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.Host.Microseconds = 20'000;

        // Act
        const bool keepRunning = application.Frame();

        // Assert
        CHECK(keepRunning);
        CHECK(seen.Updates == 1);
        CHECK(seen.Seconds == doctest::Approx(0.02F));
        CHECK(seen.Boxes == 1);
    }

    TEST_CASE("ApplicationFrameAfterALongPauseGivesTheWholeTime") {
        // Arrange
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.Host.Microseconds = 2'000'000;

        // Act
        const bool keepRunning = application.Frame();

        // Assert
        CHECK(keepRunning);
        CHECK(seen.Updates == 1);
        CHECK(seen.Seconds == doctest::Approx(2.0F));
    }

    TEST_CASE("ApplicationFrameAfterTheWindowClosedStopsWithoutDrawing") {
        // Arrange
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.Host.IsOpen = false;

        // Act
        const bool keepRunning = application.Frame();

        // Assert
        CHECK_FALSE(keepRunning);
        CHECK(seen.Boxes == 0);
    }

    TEST_CASE("ApplicationFrameWithRightKeyHeldMovesRight") {
        // Arrange
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.Host.Keys = {bfrost::platform::Key::Right};
        seen.Host.Microseconds = 20'000;

        // Act
        const bool keepRunning = application.Frame();

        // Assert
        CHECK(keepRunning);
        CHECK(seen.MoveX == 1.0F);
    }
}  // namespace
