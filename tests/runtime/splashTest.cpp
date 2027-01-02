#include "splash.h"

#include "../application/fakeAudio.h"

#include <base/buildConfig.h>

#include <assets/assetPack.h>
#include <doctest/doctest.h>

#include <array>
#include <memory>
#include <span>
#include <vector>

namespace
{
    using bfrost::f32;
    using bfrost::u32;

    using Bytes = std::span<const unsigned char>;

    constexpr std::array<unsigned char, 1> PICTURE{'p'};
    constexpr std::array<unsigned char, 1> WAVE{'w'};

    struct Seen
    {
        bfrost::Vec2 Screen{1280.0F, 720.0F};
        bfrost::Vec2 Covered{0.0F, 0.0F};
        bfrost::Vec2 At{0.0F, 0.0F};
        bfrost::Vec2 Size{0.0F, 0.0F};
        bfrost::u8 Veil = 0;
        std::vector<Bytes> Added;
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

        u32 AddImage(Bytes picture) override
        {
            Record.Added.push_back(picture);
            return 1;
        }

        void SetShaders(const bfrost::renderer::GameShaders&) override {}

        void BeginFrame(const bfrost::renderer::Camera&) override {}

        void DrawBox(const bfrost::Transform&, bfrost::Color) override {}

        void DrawMesh(u32, const bfrost::Transform&) override {}

        void EndWorld() override {}

        bfrost::f32 PixelDensity() const override
        {
            return 1.0F;
        }

        bfrost::Vec2 ScreenSize() const override
        {
            return Record.Screen;
        }

        void DrawText(std::string_view, bfrost::Vec2, f32, bfrost::Color) override {}

        void DrawRect(bfrost::Vec2, bfrost::Vec2 size, bfrost::Color tint) override
        {
            Record.Covered = size;
            Record.Veil = tint.A;
        }

        void DrawImage(u32, bfrost::Vec2 at, bfrost::Vec2 size) override
        {
            Record.At = at;
            Record.Size = size;
        }

        bfrost::u32 SetPixels(u32, bfrost::Extent2, Bytes) override
        {
            return 1;
        }

        void DrawTriangles(u32, std::span<const bfrost::renderer::Corner>, std::span<const bfrost::u16>, bfrost::Vec2,
                           bfrost::Vec2) override
        {
        }

        bfrost::renderer::FrameStats Stats() const override
        {
            return {};
        }

        std::string_view Backend() const override
        {
            return "fake";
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

        std::string_view Font() const override
        {
            return "spy.ttf";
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
        explicit Show(bfrost::Vec2 screen = {1280.0F, 720.0F})
        {
            Record.Screen = screen;
            Splash.OnStart(Shared);
        }

        void Play(u32 updates, f32 seconds = 0.1F)
        {
            for (u32 update = 0; update < updates; ++update)
            {
                Splash.OnUpdate(Shared, seconds);
                Splash.OnDrawOverlay(Shared);
                Splash.OnDrawHud(Overlay);
            }
        }

        bfrost::renderer::GameShaders Shaders() const
        {
            return Splash.Shaders();
        }

        std::string_view Font() const
        {
            return Splash.Font();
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
        bfrost::runtime::Splash Splash{std::make_unique<SpyGame>(Record), PICTURE, WAVE};
    };

    TEST_CASE("SplashIsAddedInReleaseAndDistOnlyWithItsPicturesAndSound")
    {
        Show show;
        Seen seen;
        FakeRenderer renderer{seen};
        FakeMixer mixer;
        FakeAudio audio{mixer};
        bfrost::application::GameContext& shared = show.Context();
        bfrost::application::GameContext context{shared.World,  shared.Input,  renderer,     audio,
                                                 shared.Assets, shared.Camera, shared.Models};
        const std::unique_ptr<bfrost::application::Game> game =
            bfrost::runtime::AddSplash(std::make_unique<SpyGame>(seen));

        game->OnStart(context);
        game->OnUpdate(context, 0.1F);

        CHECK(seen.Updates == (bfrost::IS_OPTIMIZED ? 0 : 1));
        CHECK(seen.Added.size() == (bfrost::IS_OPTIMIZED ? 1 : 0));
        CHECK(mixer.Sounds == (bfrost::IS_OPTIMIZED ? 1 : 0));
    }

    TEST_CASE("SplashFadesThePictureIn")
    {
        Show show;

        show.Play(1, 0.0F);

        CHECK(show.Saw().Starts == 1);
        CHECK(show.Saw().Added.size() == 1);
        CHECK(show.Saw().Veil == 255);
    }

    TEST_CASE("SplashHoldsThePictureClear")
    {
        Show show;

        show.Play(12);

        CHECK(show.Saw().Veil == 0);
        CHECK(show.Saw().Updates == 0);
        CHECK(show.Saw().Overlays == 0);
    }

    TEST_CASE("SplashFadesThePictureOutByItsEnd")
    {
        Show show;

        show.Play(25);

        CHECK(show.Saw().Veil == 255);
        CHECK(show.Saw().Updates == 0);
    }

    TEST_CASE("SplashAfterTwoAndAHalfSecondsHandsOverToTheGame")
    {
        Show show;
        show.Play(25);

        show.Play(1);

        CHECK(show.Saw().Updates == 1);
        CHECK(show.Saw().Overlays == 1);
    }

    TEST_CASE("SplashIsNotShortenedByAStall")
    {
        Show show;

        show.Play(2, 60.0F);

        CHECK(show.Saw().Updates == 0);
    }

    TEST_CASE("SplashPlaysItsSoundOnce")
    {
        Show show;

        show.Play(30);

        CHECK(show.Heard().Played == std::vector<u32>{1});
    }

    TEST_CASE("SplashKeepsItsShapeInATallWindow")
    {
        Show show{{640.0F, 1000.0F}};

        show.Play(1);

        CHECK(show.Saw().Covered == show.Saw().Screen);
        CHECK(show.Saw().Size == bfrost::Vec2{640.0F, 360.0F});
        CHECK(show.Saw().At == bfrost::Vec2{0.0F, 320.0F});
    }

    TEST_CASE("SplashHidesTheGameHudUntilItEnds")
    {
        Show show;
        show.Play(1);
        const u32 during = show.Saw().Huds;

        show.Play(30);

        CHECK(during == 0);
        CHECK(show.Saw().Huds > 0);
    }

    TEST_CASE("SplashGivesTheGameShaders")
    {
        const Show show;

        const bfrost::renderer::GameShaders shaders = show.Shaders();

        CHECK(shaders.SurfaceCode != nullptr);
    }

    TEST_CASE("SplashGivesTheGameFont")
    {
        const Show show;

        const std::string_view font = show.Font();

        CHECK(font == "spy.ttf");
    }

}  // namespace
