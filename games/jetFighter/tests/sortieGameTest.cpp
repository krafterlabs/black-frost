#include "session.h"

namespace
{
    using namespace rimerun::testing;

    void StartTheSortie(Session& session)
    {
        session.Tap(Button::Down);
        session.Tap(Button::Enter);
        session.Play(PAST_THE_COUNTDOWN);
    }

    TEST_CASE("GameStartScreenOffersTheSortie")
    {
        Session session{true, false};

        session.Tap(Button::Down);

        CHECK(session.Shows("SORTIE"));
        CHECK(session.Shows("THREE WAVES OF ENEMY JETS"));
    }

    TEST_CASE("GameSortieShowsHealthAmmunitionWaveAndScore")
    {
        Session session{true, false};

        StartTheSortie(session);

        CHECK(session.After("HULL") == "100%");
        CHECK(session.After("GUN") == "500");
        CHECK(session.Shows("WAVE 1/3"));
        CHECK(session.Shows("BANDITS 2"));
        CHECK(session.Shows("RADAR"));
        CHECK(session.Shows("COMMAND: TWO BANDITS"));
        CHECK(session.Shows("SCORE"));
        CHECK_FALSE(session.Shows("GATES"));
    }

    TEST_CASE("GameLeftClickAndGunKeyFire")
    {
        Session session{true, false};
        StartTheSortie(session);

        session.Hold(Button::MouseLeft, 30);
        session.Play(1);
        const bool hasClickFired = session.After("GUN") != "500";
        session.Tap(Button::R);
        session.Play(PAST_THE_COUNTDOWN);
        session.Hold(Button::J, 30);
        session.Play(1);

        CHECK(hasClickFired);
        CHECK(session.After("GUN") != "500");
        CHECK(std::ranges::count(session.Audio().Played, GUN_SOUND) > 0);
    }

    TEST_CASE("GameRightClickWithoutALockSaysSo")
    {
        Session session{true, false};
        StartTheSortie(session);
        session.Hold(Button::A, 120);

        session.Tap(Button::MouseRight);

        CHECK(session.Shows("NO LOCK"));
    }

    TEST_CASE("GameFlareKeyDropsAFlare")
    {
        Session session{true, false};
        StartTheSortie(session);

        session.Tap(Button::F);

        CHECK(session.After("FLARE") == "7");
    }

    TEST_CASE("GameSortieCrashingThreeTimesShowsTheResult")
    {
        Session session{true, false};
        StartTheSortie(session);

        session.Window().Down.insert(Button::S);
        session.PlayUntilShown("SHOT DOWN", 6000);
        session.Window().Down.clear();

        CHECK(session.Shows("SHOT DOWN"));
        CHECK(session.Shows("RANK"));
        CHECK(session.Shows("Score"));
        CHECK(session.Shows("ENTER  MENU"));
    }

    TEST_CASE("GameEnterAfterTheSortieReturnsToTheStartScreen")
    {
        Session session{true, false};
        StartTheSortie(session);
        session.Window().Down.insert(Button::S);
        session.PlayUntilShown("SHOT DOWN", 6000);
        session.Window().Down.clear();
        REQUIRE(session.Shows("SHOT DOWN"));

        session.Tap(Button::Enter);

        CHECK(session.Shows("RIME RUN"));
    }
}  // namespace
