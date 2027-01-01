#include "../assets/meshPack.h"
#include "fakeAudio.h"
#include "fakeRenderer.h"
#include "fakeWindow.h"

#include <application/application.h>

#include <doctest/doctest.h>

#include <memory>

namespace
{
    using bfrost::f32;
    using bfrost::u32;

    struct Seen
    {
        FakeWindowState WindowState;
        FakeScreen Screen;
        FakeMixer Mixer;
        bfrost::application::DebugReport Report;
        bfrost::application::DebugPointer Pointer;
        u32 Draws = 0;
        bool TakesPointer = false;
        bool IsClickSeen = false;
    };

    class SpyEditor final : public bfrost::application::EditorWindow
    {
    public:
        explicit SpyEditor(Seen& seen) : Record(seen) {}

        bfrost::Extent2 PictureSize(bfrost::Vec2) const override
        {
            return {640, 360};
        }

        bool IsTyping() const override
        {
            return false;
        }

        bool Draw(bfrost::world::World&, const bfrost::application::DebugReport& report, u32,
                  const bfrost::application::DebugPointer& pointer, bfrost::renderer::Renderer&) override
        {
            ++Record.Draws;
            Record.Report = report;
            Record.Pointer = pointer;
            return Record.TakesPointer;
        }

    private:
        Seen& Record;
    };

    class ClickGame final : public bfrost::application::Game
    {
    public:
        explicit ClickGame(Seen& seen) : Record(seen) {}

        void OnStart(bfrost::application::GameContext& context) override
        {
            Click = context.Input.AddButton({bfrost::platform::Button::MouseLeft});
            context.World.Create();
            context.Camera = {.Position = {1.0F, 2.0F, 3.0F},
                              .Target = {0.0F, 0.0F, 0.0F},
                              .Up = {0.0F, 0.0F, 1.0F},
                              .FieldOfView = 60.0F,
                              .Clear = {},
                              .Near = 2.0F,
                              .Far = 90.0F};
        }

        void OnUpdate(bfrost::application::GameContext& context, f32) override
        {
            Record.IsClickSeen = context.Input.IsDown(Click);
        }

    private:
        Seen& Record;
        bfrost::application::ActionId Click;
    };

    bfrost::application::Application MakeApplication(Seen& seen)
    {
        return {{.Window = std::make_unique<FakeWindow>(seen.WindowState),
                 .Renderer = std::make_unique<FakeRenderer>(seen.Screen),
                 .Audio = std::make_unique<FakeAudio>(seen.Mixer),
                 .Assets = bfrost::assets::AssetPack::LoadFromMemory(bfrost::testing::MeshPack()),
                 .Editor = std::make_unique<SpyEditor>(seen)},
                std::make_unique<ClickGame>(seen)};
    }

    TEST_CASE("DebugReportAfterAFrameGivesItsTimeEntitiesAndBackend")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.WindowState.Microseconds += 20'000;

        REQUIRE(application.Frame());

        CHECK(seen.Draws == 1);
        CHECK(seen.Report.FrameSeconds == doctest::Approx(0.02));
        CHECK(seen.Report.Entities == 1);
        CHECK(seen.Report.Backend == "fake");
    }

    TEST_CASE("DebugReportGivesTheGameCameraAndItsLens")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);

        REQUIRE(application.Frame());

        CHECK(seen.Report.Camera == bfrost::Vec3{1.0F, 2.0F, 3.0F});
        CHECK(seen.Report.CameraUp == bfrost::Vec3{0.0F, 0.0F, 1.0F});
        CHECK(seen.Report.FieldOfView == 60.0F);
        CHECK(seen.Report.Near == 2.0F);
        CHECK(seen.Report.Far == 90.0F);
    }

    TEST_CASE("DebugReportThatTakesThePointerKeepsTheClickFromTheGame")
    {
        Seen seen;
        seen.TakesPointer = true;
        bfrost::application::Application application = MakeApplication(seen);
        REQUIRE(application.Frame());
        seen.WindowState.Down = {bfrost::platform::Button::MouseLeft};

        REQUIRE(application.Frame());

        CHECK_FALSE(seen.IsClickSeen);
        CHECK(seen.Pointer.IsDown);
    }

    TEST_CASE("DebugReportThatLeavesThePointerGivesTheGameItsClick")
    {
        Seen seen;
        bfrost::application::Application application = MakeApplication(seen);
        seen.WindowState.Down = {bfrost::platform::Button::MouseLeft};

        REQUIRE(application.Frame());

        CHECK(seen.IsClickSeen);
    }

}  // namespace
