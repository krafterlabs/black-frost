#include "session.h"

namespace
{
    using namespace rimerun::testing;

    void StartTheGateRun(Session& session)
    {
        session.Tap(Button::Enter);
    }

    TEST_CASE("GameRunCountsDownBeforeTheJetMoves")
    {
        Session session{true, false};
        StartTheGateRun(session);
        const bfrost::Vec3 held = session.JetPosition();

        session.Play(60);

        CHECK(session.Shows("GET READY"));
        CHECK(session.Shows("00:00"));
        CHECK(session.JetPosition() == held);
    }

    TEST_CASE("GameCountdownEndsWithGoAndTheJetFlies")
    {
        Session session{true, false};
        StartTheGateRun(session);
        const bfrost::Vec3 held = session.JetPosition();

        session.PlayUntilShown("GO", 240);
        session.Play(10);

        CHECK(session.Shows("GO"));
        CHECK(session.JetPosition().z < held.z);
        CHECK(session.Heard(COUNT_SOUND) == 3);
        CHECK(session.Heard(GO_SOUND) == 1);
    }

    TEST_CASE("GamePauseHoldsTheCountdown")
    {
        Session session{true, false};
        StartTheGateRun(session);
        session.Tap(Button::P);

        session.Play(400);

        CHECK(session.Shows("PAUSED"));
        CHECK(session.Heard(GO_SOUND) == 0);
    }

    TEST_CASE("GameMenuMoveAndConfirmAreHeard")
    {
        Session session{true, false};

        session.Tap(Button::Down);
        session.Tap(Button::Enter);

        CHECK(session.Heard(MOVE_SOUND) == 1);
        CHECK(session.Heard(CONFIRM_SOUND) == 1);
    }

    TEST_CASE("GameStartScreenPlaysItsMusicAndHidesTheGates")
    {
        Session session{true, false};

        session.Play(5);

        CHECK(session.Audio().Looped.at(MENU_MUSIC).Volume > 0.0F);
        CHECK(session.Audio().Looped.at(FLIGHT_MUSIC).Volume == 0.0F);
        CHECK(session.Size(OTHER_GATE) == 0.0F);
    }

    TEST_CASE("GameFlyingPlaysTheWindAndTheFlightMusic")
    {
        Session session;

        session.Play(5);

        CHECK(session.Audio().Looped.at(WIND_SOUND).Volume > 0.0F);
        CHECK(session.Audio().Looped.at(FLIGHT_MUSIC).Volume > 0.0F);
        CHECK(session.Audio().Looped.at(MENU_MUSIC).Volume == 0.0F);
    }

    TEST_CASE("GameMuteKeySilencesEverything")
    {
        Session session;
        session.Tap(Button::M);
        const std::ptrdiff_t heard = session.Heard(MOVE_SOUND);

        session.Tap(Button::P);
        session.Tap(Button::Enter);
        session.Tap(Button::Down);

        CHECK(session.Heard(MOVE_SOUND) == heard);
        CHECK(
            std::ranges::all_of(session.Audio().Looped, [](const auto& sound) { return sound.second.Volume == 0.0F; }));
    }

    TEST_CASE("GamePassingAGateIsHeardAndShown")
    {
        Session session{true, false};
        StartTheGateRun(session);

        session.PlayUntilShown("GATES 1/10", 700);

        CHECK(session.Heard(GATE_SOUND) == 1);
        CHECK(session.Shows("GATE CLEARED"));
    }

    TEST_CASE("GameFinishIsHeardAndCountsTheTimeUp")
    {
        Session session{true, false};
        StartTheGateRun(session);

        session.FlyTheCourse(6000);
        const bool wasCounting = session.Shows("00:00.");
        session.Play(120);

        CHECK(wasCounting);
        CHECK_FALSE(session.Shows("00:00."));
        CHECK(session.Shows("NEW BEST"));
        CHECK(session.Heard(FINISH_SOUND) == 1);
    }
}  // namespace
