#include "splash.h"

#include "../application/fakeAudio.h"

#include <base/buildConfig.h>

#include <assets/assetPack.h>
#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace
{
    using bfrost::f32;
    using bfrost::u32;
    using bfrost::renderer::ImagePlacement;

    constexpr u32 LAYER = 1024;
    constexpr u32 SWEEP = 512;
    constexpr u32 NAME = 2400;

    struct Drawn
    {
        u32 Width = 0;
        ImagePlacement Placement;
    };

    struct Seen
    {
        bfrost::Vec2 Screen{1920.0F, 1080.0F};
        bfrost::Vec2 Covered{0.0F, 0.0F};
        bfrost::u8 CoverAlpha = 0;
        std::map<u32, u32> ImageWidths;
        std::vector<Drawn> Images;
        std::vector<std::string> Texts;
        u32 Starts = 0;
        u32 Updates = 0;
        u32 Overlays = 0;
        u32 Huds = 0;
    };

    class FakeRenderer final : public bfrost::renderer::Renderer
    {
    public:
        explicit FakeRenderer(Seen& seen) : Record(seen) {}

        u32 AddMesh(std::span<const bfrost::Vec3>, std::span<const bfrost::Color>) override
        {
            return 1;
        }

        u32 AddImage(std::span<const unsigned char> png) override
        {
            REQUIRE(png.size() > 24);
            REQUIRE(std::ranges::equal(png.first(4), std::array<unsigned char, 4>{0x89, 'P', 'N', 'G'}));
            const u32 image = static_cast<u32>(Record.ImageWidths.size()) + 1;
            Record.ImageWidths[image] = static_cast<u32>(png[18]) << 8U | static_cast<u32>(png[19]);
            return image;
        }

        void SetShaders(const bfrost::renderer::GameShaders&) override {}

        void BeginFrame(const bfrost::renderer::Camera&) override
        {
            Record.Images.clear();
        }

        void DrawBox(const bfrost::Transform&, bfrost::Color) override {}

        void DrawMesh(u32, const bfrost::Transform&) override {}

        void EndWorld() override {}

        bfrost::Vec2 ScreenSize() const override
        {
            return Record.Screen;
        }

        void DrawText(std::string_view text, bfrost::Vec2, f32, bfrost::Color) override
        {
            Record.Texts.emplace_back(text);
        }

        void DrawRect(bfrost::Vec2, bfrost::Vec2 size, bfrost::Color tint) override
        {
            Record.Covered = size;
            Record.CoverAlpha = tint.A;
        }

        void DrawImage(u32 image, const ImagePlacement& placement) override
        {
            Record.Images.push_back({Record.ImageWidths.at(image), placement});
        }

        void EndFrame() override {}

    private:
        Seen& Record;
    };

    class SpyGame final : public bfrost::application::Game
    {
    public:
        explicit SpyGame(Seen& seen) : Record(seen) {}

        void OnStart(bfrost::application::GameContext&) override
        {
            ++Record.Starts;
        }

        void OnUpdate(bfrost::application::GameContext&, f32) override
        {
            ++Record.Updates;
        }

        void OnDrawOverlay(bfrost::application::GameContext&) override
        {
            ++Record.Overlays;
        }

        bfrost::renderer::GameShaders Shaders() const override
        {
            return {.SurfaceCode = "surface", .BackgroundCode = nullptr, .Values = {}};
        }

        void OnDrawHud(bfrost::application::Hud&) override
        {
            ++Record.Huds;
        }

    private:
        Seen& Record;
    };

    class Show
    {
    public:
        explicit Show(bfrost::Vec2 screen = {1920.0F, 1080.0F})
        {
            Record.Screen = screen;
            Splash.OnStart(Shared);
        }

        void Play(u32 frames, f32 seconds = 0.1F)
        {
            for (u32 frame = 0; frame < frames; ++frame)
            {
                Splash.OnUpdate(Shared, seconds);
                Renderer.BeginFrame(Shared.Camera);
                Splash.OnDrawOverlay(Shared);
                Splash.OnDrawHud(Overlay);
            }
        }

        bfrost::renderer::GameShaders Shaders() const
        {
            return Splash.Shaders();
        }

        bfrost::application::GameContext& Context() [[clang::lifetimebound]]
        {
            return Shared;
        }

        const FakeMixer& Heard() const
        {
            return Mixer;
        }

        const Seen& Saw() const
        {
            return Record;
        }

        std::vector<ImagePlacement> ImagesOfWidth(u32 width) const
        {
            std::vector<ImagePlacement> placements;
            for (const Drawn& drawn : Record.Images)
            {
                if (drawn.Width == width)
                {
                    placements.push_back(drawn.Placement);
                }
            }

            return placements;
        }

    private:
        Seen Record;
        FakeRenderer Renderer{Record};
        FakeMixer Mixer;
        FakeAudio Audio{Mixer};
        bfrost::world::World World;
        bfrost::application::InputActions Input;
        bfrost::assets::AssetPack Assets;
        bfrost::application::ModelLibrary Models{Renderer, Assets};
        bfrost::application::Hud Overlay{Renderer};
        bfrost::application::GameContext Shared{World, Input, Renderer, Audio, Assets, {}, Models};
        bfrost::runtime::Splash Splash{std::make_unique<SpyGame>(Record)};
    };

    TEST_CASE("SplashIsAddedInReleaseAndDistOnly")
    {
        Show show;
        Seen seen;
        const std::unique_ptr<bfrost::application::Game> game =
            bfrost::runtime::AddSplash(std::make_unique<SpyGame>(seen));
        game->OnStart(show.Context());

        game->OnUpdate(show.Context(), 0.1F);

        CHECK(seen.Updates == (bfrost::IS_OPTIMIZED ? 0 : 1));
    }

    TEST_CASE("SplashHoldsTheGameForFiveSeconds")
    {
        Show show;

        show.Play(50);

        CHECK(show.Saw().Starts == 1);
        CHECK(show.Saw().Updates == 0);
        CHECK(show.Saw().Overlays == 0);
        CHECK(show.Saw().Covered == show.Saw().Screen);
    }

    TEST_CASE("SplashOverForFiveSecondsHandsOverToTheGame")
    {
        Show show;
        show.Play(50);

        show.Play(1);

        CHECK(show.Saw().Updates == 1);
        CHECK(show.Saw().Overlays == 1);
        CHECK(show.Saw().Images.empty());
    }

    TEST_CASE("SplashIsNotShortenedByAStall")
    {
        Show show;
        show.Play(1, 60.0F);

        show.Play(1);

        CHECK(show.Saw().Updates == 0);
    }

    TEST_CASE("SplashArtIsCompiledIntoTheRuntime")
    {
        const Show show;

        const std::size_t images = show.Saw().ImageWidths.size();

        CHECK(images == 24);
    }

    TEST_CASE("SplashFirstFrameShowsAFaintFaceAndNoName")
    {
        Show show;

        show.Play(1);

        CHECK(show.ImagesOfWidth(NAME).empty());
        REQUIRE_FALSE(show.ImagesOfWidth(LAYER).empty());
        CHECK(show.ImagesOfWidth(LAYER).front().Opacity < 0.5F);
    }

    TEST_CASE("SplashRimPiecesStartNearerTheViewerThanTheyLand")
    {
        Show show;
        show.Play(4);
        const std::vector<ImagePlacement> flying = show.ImagesOfWidth(LAYER);

        show.Play(8);

        const std::vector<ImagePlacement> landed = show.ImagesOfWidth(LAYER);
        CHECK(flying.at(1).Size.x > flying.at(0).Size.x * 1.5F);
        REQUIRE(landed.size() == 7);
        CHECK(landed[1].Size.x == doctest::Approx(static_cast<double>(landed[0].Size.x)).epsilon(0.01));
        CHECK(landed[1].Degrees == doctest::Approx(0.0).epsilon(0.01));
    }

    TEST_CASE("SplashLockedHexagonSendsOutARing")
    {
        Show show;
        show.Play(11);
        const std::size_t before = show.ImagesOfWidth(LAYER).size();

        show.Play(2);

        CHECK(before == 7);
        CHECK(show.ImagesOfWidth(LAYER).size() == 13);
    }

    TEST_CASE("SplashAssemblesAtTheCentreAndThenMakesRoomForTheName")
    {
        Show show;
        show.Play(15);
        const ImagePlacement assembling = show.ImagesOfWidth(LAYER).front();

        show.Play(15);

        const ImagePlacement settled = show.ImagesOfWidth(LAYER).front();
        CHECK(assembling.Centre.y == doctest::Approx(540.0));
        CHECK(settled.Centre.y < 450.0F);
        CHECK(settled.Size.x < assembling.Size.x);
    }

    TEST_CASE("SplashRevealsTheNameFromItsBaselineAndThenTheWordEngine")
    {
        Show show;
        show.Play(25);
        const std::vector<ImagePlacement> early = show.ImagesOfWidth(NAME);

        show.Play(9);

        const std::vector<ImagePlacement> late = show.ImagesOfWidth(NAME);
        REQUIRE(early.size() == 1);
        REQUIRE(late.size() == 2);
        CHECK(early[0].Bottom < late[0].Bottom);
        CHECK(late[0].Bottom == late[1].Top);
        CHECK(late[0].Centre.y < late[1].Centre.y);
    }

    TEST_CASE("SplashSweepCrossfadesTwoFramesOnlyWhileItRuns")
    {
        Show show;
        show.Play(33);
        const std::size_t during = show.ImagesOfWidth(SWEEP).size();

        show.Play(7);

        CHECK(during == 2);
        CHECK(show.ImagesOfWidth(SWEEP).empty());
    }

    TEST_CASE("SplashExitPushesTowardTheViewer")
    {
        Show show;
        show.Play(42);
        const f32 held = show.ImagesOfWidth(LAYER).front().Size.x;

        show.Play(6);

        CHECK(show.ImagesOfWidth(LAYER).front().Size.x > held * 1.05F);
    }

    TEST_CASE("SplashLastFrameRevealsTheGameAndDrawsNoText")
    {
        Show show;

        show.Play(50);

        CHECK(
            std::ranges::all_of(show.Saw().Images, [](const Drawn& drawn) { return drawn.Placement.Opacity == 0.0F; }));
        CHECK(show.Saw().CoverAlpha == 0);
        CHECK(show.Saw().Texts.empty());
    }

    TEST_CASE("SplashPlaysItsSoundOnce")
    {
        Show show;

        show.Play(50);

        CHECK(show.Heard().Played == std::vector<u32>{1});
    }

    TEST_CASE("SplashSoundStrikesWhenTheHexagonLocksAndTheSpikeLands")
    {
        const Show show;
        const std::vector<f32>& samples = show.Heard().Samples.at(0);
        const f32 rate = static_cast<f32>(show.Heard().Rates.at(0));
        const auto loudness = [&samples, rate](f32 from)
        {
            f32 sum = 0.0F;
            for (std::size_t at = static_cast<std::size_t>(from * rate);
                 at < static_cast<std::size_t>((from + 0.08F) * rate); ++at)
            {
                sum += samples.at(at) * samples.at(at);
            }

            return sum;
        };

        const f32 lock = loudness(1.2F);
        const f32 impact = loudness(1.9F);

        CHECK(lock > 2.0F * loudness(1.11F));
        CHECK(impact > 2.0F * loudness(1.81F));
    }

    TEST_CASE("SplashSoundIsShorterThanTheSplashAndEndsQuietly")
    {
        const Show show;

        const std::vector<f32>& samples = show.Heard().Samples.at(0);

        CHECK(samples.size() <= 5U * show.Heard().Rates.at(0));
        CHECK(std::ranges::max(samples) > 0.2F);
        CHECK(std::ranges::max(samples) <= 1.0F);
        CHECK(std::ranges::min(samples) >= -1.0F);
        CHECK(samples.front() == doctest::Approx(0.0));
        CHECK(samples.back() == doctest::Approx(0.0).epsilon(0.01));
    }

    TEST_CASE("SplashLastFrameHasFadedOutAndDrawsNoText")
    {
        Show show;

        show.Play(50);

        CHECK(
            std::ranges::all_of(show.Saw().Images, [](const Drawn& drawn) { return drawn.Placement.Opacity == 0.0F; }));
        CHECK(show.Saw().Texts.empty());
    }

    TEST_CASE("SplashScalesToAnyWindowAndStaysCentred")
    {
        Show wide;
        Show tall{{640.0F, 1000.0F}};

        wide.Play(27);
        tall.Play(27);

        const ImagePlacement large = wide.ImagesOfWidth(LAYER).front();
        const ImagePlacement small = tall.ImagesOfWidth(LAYER).front();
        CHECK(large.Size.x == doctest::Approx(static_cast<double>(small.Size.x * 3.0F)));
        CHECK(small.Centre.x == doctest::Approx(320.0));
        CHECK(small.Centre.y > 320.0F);
        CHECK(small.Centre.y < 500.0F);
    }

    TEST_CASE("SplashHidesTheGameHudUntilItEnds")
    {
        Show show;
        show.Play(1);
        const u32 during = show.Saw().Huds;

        show.Play(60);

        CHECK(during == 0);
        CHECK(show.Saw().Huds > 0);
    }

    TEST_CASE("SplashGivesTheGameShaders")
    {
        const Show show;

        const bfrost::renderer::GameShaders shaders = show.Shaders();

        CHECK(shaders.SurfaceCode != nullptr);
    }

}  // namespace
