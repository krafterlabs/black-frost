#include "session.h"

namespace
{
    using namespace rimerun::testing;

    TEST_CASE("GameStartShowsSpeedHeightAndClockWithoutAKeyList")
    {
        Session session;

        session.Play(1);

        CHECK(session.Shows("KM/H"));
        CHECK(session.Shows("342"));
        CHECK(session.Shows("ALT M"));
        CHECK(session.Shows("70"));
        CHECK(session.Shows("00:00"));
        CHECK_FALSE(session.Shows("SHIFT"));
        CHECK_FALSE(session.Shows("PAUSED"));
    }

    TEST_CASE("GameWithNoInputFliesTheJetNorth")
    {
        Session session;
        const bfrost::Vec3 start = session.JetPosition();

        session.Play(60);

        CHECK(session.JetPosition().z < start.z - 80.0F);
        CHECK(session.JetPosition().x == doctest::Approx(start.x));
    }

    TEST_CASE("GameRightKeyTurnsTheJetRight")
    {
        Session session;
        const bfrost::Vec3 start = session.JetPosition();

        session.Hold(Button::D, 60);

        CHECK(session.JetPosition().x > start.x + 5.0F);
    }

    TEST_CASE("GameBoostKeyLightsTheFlameAndRaisesTheSpeed")
    {
        Session session;

        session.Hold(Button::LeftShift, 60);

        CHECK(session.Size(FLAME) > 0.0F);
        CHECK(session.After("KM/H") != "342");
    }

    TEST_CASE("GamePauseKeyStopsTheJetAndTheClock")
    {
        Session session;
        session.Play(90);
        session.Tap(Button::P);
        const bfrost::Vec3 held = session.JetPosition();

        session.Play(120);

        CHECK(session.Shows("PAUSED"));
        CHECK(session.Shows("00:01"));
        CHECK(session.JetPosition() == held);
    }

    TEST_CASE("GamePauseKeyPressedAgainResumes")
    {
        Session session;
        session.Tap(Button::P);
        const bfrost::Vec3 held = session.JetPosition();

        session.Tap(Button::P);
        session.Play(30);

        CHECK_FALSE(session.Shows("PAUSED"));
        CHECK(session.JetPosition().z < held.z);
    }

    TEST_CASE("GameWindowLosingFocusPauses")
    {
        Session session;

        session.Window().IsFocused = false;
        session.Play(2);

        CHECK(session.Shows("PAUSED"));
    }

    TEST_CASE("GameWindowWithoutFocusFromTheFirstFrameStartsPaused")
    {
        Session session{false};

        session.Play(1);

        CHECK(session.Shows("PAUSED"));
    }

    TEST_CASE("GameViewKeyHidesTheJetForTheCockpit")
    {
        Session session;
        const f32 outside = session.Size(BODY);

        session.Tap(Button::C);

        CHECK(outside == 1.0F);
        CHECK(session.Size(BODY) == 0.0F);
    }

    TEST_CASE("GameDiveIntoTheGroundCrashesThenPutsTheJetBack")
    {
        Session session;
        session.Window().Down.insert(Button::S);
        session.PlayUntilShown("CRASHED", 600);
        REQUIRE(session.Shows("CRASHED"));
        REQUIRE(session.Size(BODY) == 0.0F);

        session.Window().Down.clear();
        session.Play(150);

        CHECK_FALSE(session.Shows("CRASHED"));
        CHECK(session.Size(BODY) == 1.0F);
    }

    TEST_CASE("GameRestartKeyStartsTheFlightAgain")
    {
        Session session;
        const bfrost::Vec3 start = session.JetPosition();
        session.Play(180);

        session.Tap(Button::R);

        CHECK(session.Shows("00:00"));
        CHECK(session.JetPosition().z > start.z - 10.0F);
    }

    TEST_CASE("GameClickCapturesTheMouseAndPauseLetsItGo")
    {
        Session session;
        session.Tap(Button::MouseLeft);
        const bool wasCaptured = session.Window().IsMouseCaptured;

        session.Tap(Button::P);

        CHECK(wasCaptured);
        CHECK_FALSE(session.Window().IsMouseCaptured);
    }

    TEST_CASE("GameMouseSteersOnlyAfterTheClick")
    {
        Session session;
        const bfrost::Vec3 start = session.JetPosition();
        session.Window().Mouse = {4.0F, 0.0F};
        session.Play(30);
        const f32 free = session.JetPosition().x;

        session.Tap(Button::MouseLeft);
        session.Play(30);

        CHECK(free == doctest::Approx(start.x));
        CHECK(session.JetPosition().x > start.x + 1.0F);
    }

    TEST_CASE("GameWindowLosingFocusWhilePausedStaysPaused")
    {
        Session session;
        session.Tap(Button::P);

        session.Window().IsFocused = false;
        session.Play(2);

        CHECK(session.Shows("PAUSED"));
    }

    TEST_CASE("GameClickWhilePausedLeavesTheMouseFree")
    {
        Session session;
        session.Tap(Button::P);

        session.Tap(Button::MouseLeft);

        CHECK_FALSE(session.Window().IsMouseCaptured);
    }

    TEST_CASE("GameRestartKeySnapsTheCameraBehindTheJet")
    {
        Session session;
        session.Hold(Button::D, 120);

        session.Tap(Button::R);

        CHECK(std::abs(session.CameraPosition().x - session.JetPosition().x) < 0.5F);
    }

    TEST_CASE("GameViewKeyWhilePausedShowsTheCockpitAtOnce")
    {
        Session session;
        session.Tap(Button::P);

        session.Tap(Button::C);

        CHECK(glm::length(session.CameraPosition() - session.JetPosition()) < 6.0F);
        CHECK(session.Size(BODY) == 0.0F);
    }

    TEST_CASE("GameGivesTheRendererItsOwnLook")
    {
        const Session session;

        const std::size_t values = session.LookValues();

        CHECK(values == 5);
        CHECK(session.HasBothShaders());
    }

    TEST_CASE("GameStartGivesTheRendererItsFont")
    {
        const std::size_t packedFontBytes = 4;

        const Session session;

        CHECK(session.FontBytes() == packedFontBytes);
    }

    TEST_CASE("GameTakesTheJetFromTheAssetPack")
    {
        const Session session;

        const std::size_t corners = session.ShapeSize(BODY - 1);

        CHECK(corners == 3);
    }

    TEST_CASE("GameEngineSoundRisesWithBoost")
    {
        Session session;
        const FakeMixer::Held cruising = session.Audio().Looped.at(1);

        session.Hold(Button::LeftShift, 60);

        CHECK(session.Audio().Looped.at(1).Volume > cruising.Volume);
        CHECK(session.Audio().Looped.at(1).Pitch > cruising.Pitch);
        CHECK(cruising.Volume > 0.0F);
    }

    TEST_CASE("GamePauseSilencesTheEngine")
    {
        Session session;

        session.Tap(Button::P);
        session.Play(2);

        CHECK(session.Audio().Looped.at(1).Volume == 0.0F);
    }

    TEST_CASE("GameCrashIsHeardOnce")
    {
        Session session;

        session.Window().Down.insert(Button::S);
        session.PlayUntilShown("CRASHED", 600);
        session.Play(30);

        CHECK(session.Heard(CRASH_SOUND) == 1);
        CHECK(session.Audio().Looped.at(1).Volume == 0.0F);
    }

    TEST_CASE("GameClosedWindowEndsTheLoop")
    {
        Session session;

        session.Window().IsOpen = false;

        CHECK_FALSE(session.Frame());
    }
}  // namespace
