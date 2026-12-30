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
        constexpr u64 FRAMES_PER_SECOND = 24;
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
            return std::make_unique<Splash>(std::move(game), SPLASH_FRAMES, SPLASH_SOUND);
        }
        else
        {
            return game;
        }
    }

    Splash::Splash(std::unique_ptr<application::Game> game, std::span<const std::span<const unsigned char>> frames,
                   std::span<const unsigned char> wave)
        : Game(std::move(game)),
          Frames(frames),
          Wave(wave)
    {
    }

    renderer::GameShaders Splash::Shaders() const
    {
        return Game->Shaders();
    }

    void Splash::OnStart(application::GameContext& context)
    {
        BFROST_LOG_INFO(Engine, "splash shown marker={}", SPLASH_MARKER);
        Image = context.Renderer.AddImage(Frames.front());
        Sound = context.Audio.AddWave(Wave);
        Game->OnStart(context);
    }

    void Splash::OnUpdate(application::GameContext& context, f32 seconds)
    {
        if (Frame() < Frames.size())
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

        const usize frame = std::min(Frame(), Frames.size() - 1);
        if (frame != std::exchange(Shown, frame))
        {
            context.Renderer.ReplaceImage(Image, Frames[frame]);
        }

        const Vec2 screen = context.Renderer.ScreenSize();
        const Vec2 size = SHAPE * std::min(screen.x / SHAPE.x, screen.y / SHAPE.y);
        context.Renderer.DrawRect({0.0F, 0.0F}, screen, BACKGROUND);
        context.Renderer.DrawImage(Image, (screen - size) * 0.5F, size);
    }

    usize Splash::Frame() const
    {
        return static_cast<usize>(Microseconds * FRAMES_PER_SECOND / 1'000'000);
    }

}  // namespace bfrost::runtime
