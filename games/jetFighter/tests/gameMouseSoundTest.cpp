#include "session.h"

namespace
{
    using namespace rimerun::testing;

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
