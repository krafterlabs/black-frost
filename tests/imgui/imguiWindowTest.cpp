#include "../application/fakeRenderer.h"

#include <application/debugWindow.h>

#include <doctest/doctest.h>

#include <algorithm>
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

    bool IsPainted(const FakeScreen& screen, bfrost::Color color)
    {
        return std::ranges::any_of(screen.Tints, [&](bfrost::Color tint)
                                   { return tint.R == color.R && tint.G == color.G && tint.B == color.B; });
    }

    FakeScreen DrawnWith(const bfrost::application::DebugStyle& style)
    {
        FakeScreen screen;
        FakeRenderer renderer{screen};
        const std::unique_ptr<bfrost::application::DebugWindow> window =
            bfrost::application::DebugWindow::Create(style);
        window->Draw(REPORT, FAR_AWAY, renderer);
        window->Draw(REPORT, FAR_AWAY, renderer);
        return screen;
    }

    TEST_CASE("ImguiWindowDarkThemePaintsGraphitePanels")
    {
        const bfrost::application::DebugStyle style{.Theme = bfrost::application::DebugTheme::Dark};

        const FakeScreen screen = DrawnWith(style);

        CHECK(IsPainted(screen, {36, 36, 39}));
    }

    TEST_CASE("ImguiWindowLightThemePaintsLightPanels")
    {
        const bfrost::application::DebugStyle style{.Theme = bfrost::application::DebugTheme::Light};

        const FakeScreen screen = DrawnWith(style);

        CHECK(IsPainted(screen, {245, 245, 245}));
    }

    TEST_CASE("ImguiWindowAtDoubleScaleReachesTwiceAsFar")
    {
        FakeScreen screen;
        FakeRenderer renderer{screen};
        const std::unique_ptr<bfrost::application::DebugWindow> window =
            bfrost::application::DebugWindow::Create({.Scale = 2.0F});
        const bfrost::application::DebugPointer pointer{.At = {700.0F, 80.0F}, .IsAvailable = true};
        window->Draw(REPORT, pointer, renderer);
        window->Draw(REPORT, pointer, renderer);

        const bool isTaken = window->Draw(REPORT, pointer, renderer);

        CHECK(isTaken);
    }

}  // namespace
