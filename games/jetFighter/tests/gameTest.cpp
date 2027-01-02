#include "session.h"

#include <testing/fakeRenderer.h>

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

    TEST_CASE("GameStoppedByTheEditorGoesBackToItsStartScreen")
    {
        FakeScreen screen;
        FakeRenderer renderer{screen};
        FakeMixer mixer;
        FakeAudio audio{mixer};
        FakeWindowState state;
        FakeWindow window{state};
        const bfrost::assets::AssetPack pack = bfrost::assets::AssetPack::LoadFromMemory(JetAndFontPack());
        bfrost::world::World world;
        bfrost::application::InputActions input;
        bfrost::application::ModelLibrary models{renderer, pack};
        bfrost::application::GameContext context{world, input, renderer, audio, pack, {}, models};
        const std::unique_ptr<bfrost::application::Game> game = bfrost::application::CreateGame();
        bfrost::application::Hud hud{renderer};
        game->OnStart(context);
        for (int frame = 0; frame <= rimerun::LOADING_FRAMES; ++frame)
        {
            game->OnUpdate(context, 0.016F);
        }

        state.Down.insert(Button::Enter);
        input.Read(window, false, false);
        game->OnUpdate(context, 0.016F);

        game->OnStop(context);
        game->OnDrawHud(hud);

        CHECK(std::ranges::find(screen.Texts, "RIME RUN") != screen.Texts.end());
    }
}  // namespace
