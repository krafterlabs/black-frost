#include "splash.h"

#include <base/buildConfig.h>
#include <base/diagnostics/logMacros.h>
#include <renderer/renderer.h>
#include <runtime/run.h>

#include <splash/splashArt.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace bfrost::runtime
{
    namespace
    {
        constexpr u64 DURATION_MICROSECONDS = 2'500'000;
        constexpr f32 FADE_MICROSECONDS = 500'000.0F;
        constexpr f32 MAX_STEP_SECONDS = 0.1F;
        constexpr Color BACKGROUND{3, 6, 11, 255};
        const Vec2 SHAPE{16.0F, 9.0F};
    }  // namespace

    void Splash::OnDrawHud(application::Hud& hud)
    {
        if (!IsShowing)
        {
            Game->OnDrawHud(hud);
        }
    }

    std::unique_ptr<application::Game> AddSplash(std::unique_ptr<application::Game> game)
    {
        if constexpr (IS_OPTIMIZED)
        {
            return std::make_unique<Splash>(std::move(game), SPLASH_PICTURE, SPLASH_SOUND);
        }
        else
        {
            return game;
        }
    }

    Splash::Splash(std::unique_ptr<application::Game> game, std::span<const unsigned char> picture,
                   std::span<const unsigned char> wave)
        : Game(std::move(game)),
          Picture(picture),
          Wave(wave)
    {
    }

    renderer::GameShaders Splash::Shaders() const
    {
        return Game->Shaders();
    }

    std::string_view Splash::Font() const
    {
        return Game->Font();
    }

    void Splash::OnStart(application::GameContext& context)
    {
        BFROST_LOG_INFO(Engine, "splash shown marker={}", SPLASH_MARKER);
        Image = context.Renderer.AddImage(Picture);
        Sound = context.Audio.AddWave(Wave);
        Game->OnStart(context);
    }

    void Splash::OnUpdate(application::GameContext& context, f32 seconds)
    {
        if (Microseconds < DURATION_MICROSECONDS)
        {
            if (!std::exchange(HasSounded, true))
            {
                context.Audio.Play(Sound);
            }

            Microseconds += static_cast<u64>(std::lround(std::min(seconds, MAX_STEP_SECONDS) * 1'000'000.0F));
            return;
        }

        IsShowing = false;
        Game->OnUpdate(context, seconds);
    }

    void Splash::OnDrawOverlay(application::GameContext& context)
    {
        if (!IsShowing)
        {
            Game->OnDrawOverlay(context);
            return;
        }

        const Vec2 screen = context.Renderer.ScreenSize();
        const Vec2 size = SHAPE * std::min(screen.x / SHAPE.x, screen.y / SHAPE.y);
        const u64 left = DURATION_MICROSECONDS - std::min(Microseconds, DURATION_MICROSECONDS);
        const f32 shown = std::min(static_cast<f32>(std::min(Microseconds, left)) / FADE_MICROSECONDS, 1.0F);
        Color veil = BACKGROUND;
        veil.A = static_cast<u8>(255.0F * (1.0F - shown));
        context.Renderer.DrawRect({0.0F, 0.0F}, screen, BACKGROUND);
        context.Renderer.DrawImage(Image, (screen - size) * 0.5F, size);
        context.Renderer.DrawRect({0.0F, 0.0F}, screen, veil);
    }

}  // namespace bfrost::runtime
