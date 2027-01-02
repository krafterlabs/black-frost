#include "view/instruments.h"

#include <doctest/doctest.h>

#include <numbers>

namespace
{
    using bfrost::f32;
    using bfrost::Vec2;
    using bfrost::Vec3;
    using rimerun::Outcome;
    using rimerun::Sortie;

    constexpr f32 QUARTER = std::numbers::pi_v<f32> / 2.0F;
    const Vec3 OWN{100.0F, 50.0F, 100.0F};

    Sortie Ended(Outcome result, f32 health)
    {
        Sortie sortie;
        sortie.Result = result;
        sortie.Health = health;
        return sortie;
    }

    TEST_CASE("TapeHeadingNorthPutsNorthInTheMiddle")
    {
        const f32 heading = 0.0F;

        const auto tape = rimerun::HeadingTape(heading);

        CHECK(tape[0].Degrees == 300);
        CHECK(tape[0].Offset == doctest::Approx(-12.0F));
        CHECK(tape[12].Degrees == 0);
        CHECK(tape[12].Offset == doctest::Approx(0.0F));
        CHECK(tape[12].IsLabelled);
        CHECK(tape[15].IsMajor);
        CHECK_FALSE(tape[15].IsLabelled);
        CHECK_FALSE(tape[13].IsMajor);
    }

    TEST_CASE("TapeSlidesWithTheHeading")
    {
        const f32 heading = 2.0F * std::numbers::pi_v<f32> / 180.0F;

        const auto tape = rimerun::HeadingTape(heading);

        CHECK(tape[0].Degrees == 305);
        CHECK(tape[11].Degrees == 0);
        CHECK(tape[11].Offset == doctest::Approx(-0.4F));
    }

    TEST_CASE("RadarTargetAheadIsAboveTheMiddle")
    {
        const Vec3 north = OWN + Vec3{0.0F, 200.0F, -1000.0F};

        const Vec2 blip = rimerun::RadarBlip(OWN, 0.0F, north, 2000.0F);

        CHECK(blip.x == doctest::Approx(0.0F));
        CHECK(blip.y == doctest::Approx(-0.5F));
    }

    TEST_CASE("RadarTurnsWithTheHeading")
    {
        const Vec3 north = OWN + Vec3{0.0F, 0.0F, -1000.0F};

        const Vec2 blip = rimerun::RadarBlip(OWN, QUARTER, north, 2000.0F);

        CHECK(blip.x == doctest::Approx(-0.5F));
        CHECK(blip.y == doctest::Approx(0.0F).epsilon(0.001));
    }

    TEST_CASE("RadarTargetOutOfRangeStaysOnTheEdge")
    {
        const Vec3 far = OWN + Vec3{9000.0F, 0.0F, 9000.0F};

        const Vec2 blip = rimerun::RadarBlip(OWN, 0.0F, far, 2000.0F);

        CHECK(blip.x == doctest::Approx(1.0F));
        CHECK(blip.y == doctest::Approx(1.0F));
    }

    TEST_CASE("ClockPositionCountsFromTheNose")
    {
        const Vec3 left = OWN + Vec3{-500.0F, 0.0F, 0.0F};
        const Vec3 ahead = OWN + Vec3{0.0F, 0.0F, -500.0F};

        const bfrost::u32 toTheLeft = rimerun::ClockPosition(OWN, 0.0F, left);
        const bfrost::u32 inFront = rimerun::ClockPosition(OWN, 0.0F, ahead);
        const bfrost::u32 afterTurningLeft = rimerun::ClockPosition(OWN, -QUARTER, left);

        CHECK(toTheLeft == 9);
        CHECK(inFront == 12);
        CHECK(afterTurningLeft == 12);
    }

    TEST_CASE("HullSegmentsRoundUpAndStopAtTheEnds")
    {
        const f32 sliver = 0.5F;

        const bfrost::u32 whole = rimerun::HullSegments(rimerun::FULL_HEALTH);
        const bfrost::u32 last = rimerun::HullSegments(sliver);
        const bfrost::u32 none = rimerun::HullSegments(-5.0F);

        CHECK(whole == rimerun::HULL_SEGMENTS);
        CHECK(last == 1);
        CHECK(none == 0);
    }

    TEST_CASE("RankFollowsTheHullLeftAfterAWin")
    {
        const char spotless = rimerun::RankOf(Ended(Outcome::Won, 90.0F));
        const char good = rimerun::RankOf(Ended(Outcome::Won, 70.0F));
        const char fair = rimerun::RankOf(Ended(Outcome::Won, 40.0F));
        const char poor = rimerun::RankOf(Ended(Outcome::Won, 39.0F));

        CHECK(spotless == 'S');
        CHECK(good == 'A');
        CHECK(fair == 'B');
        CHECK(poor == 'C');
    }

    TEST_CASE("ALostSortieRanksD")
    {
        const Sortie lost = Ended(Outcome::Lost, 100.0F);

        const char rank = rimerun::RankOf(lost);

        CHECK(rank == 'D');
    }
}  // namespace
