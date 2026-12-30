#include "jetFighter.h"

#include <application/application.h>
#include <base/buildConfig.h>

#include <doctest/doctest.h>
#include <testing/fakeAudio.h>
#include <testing/fakeWindow.h>
#include <testing/meshPack.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
    using bfrost::f32;
    using bfrost::u32;
    using bfrost::platform::Button;

    constexpr u32 BODY = 3;
    constexpr u32 FLAME = 4;
    constexpr bfrost::u64 FRAME_MICROSECONDS = 16'667;

    struct Screen
    {
    public:
        std::vector<std::string> Texts;
        std::map<u32, bfrost::Transform> Meshes;
        std::set<u32> Drawn;
        std::vector<std::size_t> Shapes;
        std::size_t LookValues = 0;
        bool HasBothShaders = false;
        u32 MeshCount = 0;
        bfrost::renderer::Camera View;
    };

    class RecordingRenderer final : public bfrost::renderer::Renderer
    {
    public:
        explicit RecordingRenderer(Screen& screen) : Seen(screen) {}

        u32 AddMesh(std::span<const bfrost::Vec3> corners, std::span<const bfrost::Color> tints) override
        {
            REQUIRE(corners.size() == tints.size());
            Seen.Shapes.push_back(corners.size());
            return ++Seen.MeshCount;
        }

        void SetShaders(const bfrost::renderer::GameShaders& shaders) override
        {
            Seen.LookValues = shaders.Values.size();
            Seen.HasBothShaders = shaders.SurfaceCode != nullptr && shaders.BackgroundCode != nullptr;
        }

        u32 AddImage(std::span<const unsigned char>) override
        {
            return 1;
        }

        void ReplaceImage(u32, std::span<const unsigned char>) override {}

        void DrawImage(u32, bfrost::Vec2, bfrost::Vec2) override {}

        void BeginFrame(const bfrost::renderer::Camera& camera) override
        {
            Seen.View = camera;
            Seen.Texts.clear();
            Seen.Drawn.clear();
        }

        void DrawBox(const bfrost::Transform&, bfrost::Color) override {}

        void DrawMesh(u32 mesh, const bfrost::Transform& transform) override
        {
            Seen.Meshes[mesh] = transform;
            Seen.Drawn.insert(mesh);
        }

        void EndWorld() override {}

        bfrost::Vec2 ScreenSize() const override
        {
            return {1280.0F, 720.0F};
        }

        void DrawText(std::string_view text, bfrost::Vec2, f32, bfrost::Color) override
        {
            Seen.Texts.emplace_back(text);
        }

        void DrawRect(bfrost::Vec2, bfrost::Vec2, bfrost::Color) override {}

        void EndFrame() override {}

    private:
        Screen& Seen;
    };

    class Session
    {
    public:
        explicit Session(bool isFocused = true)
            : App({.Window = std::make_unique<FakeWindow>(WindowState),
                   .Renderer = std::make_unique<RecordingRenderer>(Seen),
                   .Audio = std::make_unique<FakeAudio>(Mixer),
                   .Assets = bfrost::assets::AssetPack::LoadFromMemory(bfrost::testing::MeshPack())},
                  rimerun::CreateJetFighter())
        {
            WindowState.IsFocused = isFocused;
            Play(1);
        }

        void Play(int frames)
        {
            for (int frame = 0; frame < frames; ++frame)
            {
                WindowState.Microseconds += FRAME_MICROSECONDS;
                REQUIRE(App.Frame());
            }
        }

        void PlayUntilShown(std::string_view words, int frames)
        {
            for (int frame = 0; frame < frames && !Shows(words); ++frame)
            {
                Play(1);
            }
        }

        void Tap(Button button)
        {
            WindowState.Down.insert(button);
            Play(1);
            WindowState.Down.erase(button);
            Play(1);
        }

        void Hold(Button button, int frames)
        {
            WindowState.Down.insert(button);
            Play(frames);
            WindowState.Down.erase(button);
        }

        bool Shows(std::string_view words) const
        {
            return std::ranges::any_of(Seen.Texts, [words](const std::string& text)
                                       { return text.find(words) != std::string::npos; });
        }

        bfrost::Vec3 JetPosition() const
        {
            return Seen.Meshes.at(BODY).Position;
        }

        std::size_t ShapeSize(std::size_t at) const
        {
            return Seen.Shapes.at(at);
        }

        std::size_t LookValues() const
        {
            return Seen.LookValues;
        }

        bool HasBothShaders() const
        {
            return Seen.HasBothShaders;
        }

        const FakeMixer& Audio() const [[clang::lifetimebound]]
        {
            return Mixer;
        }

        bfrost::Vec3 CameraPosition() const
        {
            return Seen.View.Position;
        }

        f32 Size(u32 mesh) const
        {
            return Seen.Drawn.contains(mesh) ? Seen.Meshes.at(mesh).Scale.x : 0.0F;
        }

        FakeWindowState& Window() [[clang::lifetimebound]]
        {
            return WindowState;
        }

        bool Frame()
        {
            return App.Frame();
        }

    private:
        FakeWindowState WindowState;
        Screen Seen;
        FakeMixer Mixer;
        bfrost::application::Application App;
    };

    TEST_CASE("GameStartShowsSpeedHeightClockAndHelp")
    {
        Session session;

        session.Play(1);

        CHECK(session.Shows("342 km/h"));
        CHECK(session.Shows("70 m"));
        CHECK(session.Shows("00:00"));
        CHECK(session.Shows("SHIFT: boost"));
        CHECK_FALSE(session.Shows("PAUSED"));
    }

    TEST_CASE("GameHelpGoesAwayAfterTenSeconds")
    {
        Session session;

        session.Play(620);

        CHECK(session.Shows("00:10"));
        CHECK_FALSE(session.Shows("SHIFT: boost"));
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
        CHECK_FALSE(session.Shows("342 km/h"));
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

    TEST_CASE("GameTakesTheJetFromTheAssetPack")
    {
        const Session session;

        const std::size_t corners = session.ShapeSize(2);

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

        CHECK(session.Audio().Played == std::vector<bfrost::u32>{2});
        CHECK(session.Audio().Looped.at(1).Volume == 0.0F);
    }

    TEST_CASE("GameClosedWindowEndsTheLoop")
    {
        Session session;

        session.Window().IsOpen = false;

        CHECK_FALSE(session.Frame());
    }
}  // namespace
