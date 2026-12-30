#include "../application/fakeRenderer.h"

#include <application/debugWindow.h>

#include <doctest/doctest.h>

#include <memory>

namespace
{
    const bfrost::application::DebugPointer OVER_WINDOW{.At = {1000.0F, 40.0F}, .IsAvailable = true};
    const bfrost::application::DebugPointer FAR_AWAY{.At = {40.0F, 700.0F}, .IsAvailable = true};

    const bfrost::application::DebugReport REPORT{.FrameSeconds = 0.016F, .Screen = {1280.0F, 720.0F}};

    TEST_CASE("ImguiWindowFirstDrawUploadsItsFontAndDrawsTriangles")
    {
        FakeScreen screen;
        FakeRenderer renderer{screen};
        const std::unique_ptr<bfrost::application::DebugWindow> window = bfrost::application::DebugWindow::Create();

        window->Draw(REPORT, FAR_AWAY, renderer);
        window->Draw(REPORT, FAR_AWAY, renderer);

        CHECK(screen.PixelUploads >= 1);
        CHECK(screen.Indices % 3 == 0);
        CHECK(screen.Indices > 0);
    }

    TEST_CASE("ImguiWindowUnderThePointerTakesIt")
    {
        FakeScreen screen;
        FakeRenderer renderer{screen};
        const std::unique_ptr<bfrost::application::DebugWindow> window = bfrost::application::DebugWindow::Create();
        window->Draw(REPORT, OVER_WINDOW, renderer);
        window->Draw(REPORT, OVER_WINDOW, renderer);

        const bool isTaken = window->Draw(REPORT, OVER_WINDOW, renderer);

        CHECK(isTaken);
    }

    TEST_CASE("ImguiWindowAwayFromThePointerLeavesIt")
    {
        FakeScreen screen;
        FakeRenderer renderer{screen};
        const std::unique_ptr<bfrost::application::DebugWindow> window = bfrost::application::DebugWindow::Create();
        window->Draw(REPORT, FAR_AWAY, renderer);
        window->Draw(REPORT, FAR_AWAY, renderer);

        const bool isTaken = window->Draw(REPORT, FAR_AWAY, renderer);

        CHECK_FALSE(isTaken);
    }

}  // namespace
