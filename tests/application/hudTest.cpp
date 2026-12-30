#include "fakeRenderer.h"

#include <application/hud.h>

#include <doctest/doctest.h>

namespace
{
    using bfrost::application::Anchor;
    using bfrost::application::Hud;

    struct Screen
    {
    public:
        FakeScreen Seen;
        FakeRenderer Renderer{Seen};
        Hud Overlay{Renderer};
    };

    TEST_CASE("HudTextFromTheTopLeftIsPlacedInRowsOfTheScreenHeight")
    {
        Screen screen;

        screen.Overlay.Text(Anchor::TopLeft, {1.0F, 2.0F}, 1.5F, "speed", {});

        REQUIRE(screen.Seen.TextPlaces.size() == 1);
        CHECK(screen.Seen.TextPlaces[0].At.x == doctest::Approx(20.0F));
        CHECK(screen.Seen.TextPlaces[0].At.y == doctest::Approx(40.0F));
        CHECK(screen.Seen.TextPlaces[0].Size.y == doctest::Approx(30.0F));
    }

    TEST_CASE("HudRectFromTheBottomRightCountsBackFromThatCorner")
    {
        Screen screen;

        screen.Overlay.Rect(Anchor::BottomRight, {-2.0F, -1.0F}, {2.0F, 1.0F}, {});

        REQUIRE(screen.Seen.Rects.size() == 1);
        CHECK(screen.Seen.Rects[0].At.x == doctest::Approx(1240.0F));
        CHECK(screen.Seen.Rects[0].At.y == doctest::Approx(700.0F));
        CHECK(screen.Seen.Rects[0].Size.x == doctest::Approx(40.0F));
    }

    TEST_CASE("HudBarPastItsEndsIsClamped")
    {
        Screen screen;

        screen.Overlay.Bar(Anchor::Centre, {0.0F, 0.0F}, {10.0F, 1.0F}, 2.0F, {});
        screen.Overlay.Bar(Anchor::Centre, {0.0F, 0.0F}, {10.0F, 1.0F}, -1.0F, {});

        REQUIRE(screen.Seen.Rects.size() == 2);
        CHECK(screen.Seen.Rects[0].Size.x == doctest::Approx(200.0F));
        CHECK(screen.Seen.Rects[1].Size.x == doctest::Approx(0.0F));
        CHECK(screen.Seen.Rects[0].At.x == doctest::Approx(640.0F));
    }

}  // namespace
