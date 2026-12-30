#include "splash.h"

#include <base/buildConfig.h>
#include <base/diagnostics/logMacros.h>
#include <renderer/renderer.h>
#include <runtime/run.h>

#include <splash/splashArt.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace bfrost::runtime
{
    namespace
    {
        constexpr u64 DURATION_MICROSECONDS = 5'000'000;
        constexpr f32 MAX_STEP_SECONDS = 0.1F;

        constexpr u32 SOUND_RATE = 44'100;
        constexpr f32 SOUND_SECONDS = 3.2F;
        constexpr f32 CHIME_SECONDS = 1.05F;

        constexpr Color BACKGROUND{3, 6, 11, 255};
        const Vec2 STAGE{640.0F, 360.0F};
        const Vec2 EMBLEM_CENTRE{320.0F, 141.8F};
        constexpr f32 EMBLEM_SIZE = 167.3F;
        constexpr f32 EMBLEM_UNIT = EMBLEM_SIZE / 200.0F;
        constexpr f32 SPIKE_BASE = 78.0F * EMBLEM_UNIT;
        constexpr f32 GLOW_SIZE = 592.0F;
        const Vec2 NAME_CENTRE{320.0F, 274.1F};
        const Vec2 NAME_SIZE{401.8F, 87.1F};
        constexpr f32 NAME_SPLIT = 0.627F;

        constexpr usize FACE = 0;
        constexpr usize RIM = 1;
        constexpr usize SPIKE = 7;
        constexpr usize GLOW = 10;
        constexpr usize NAME = 11;
        constexpr usize SWEEP = 12;
        constexpr usize SWEEP_FRAMES = 12;

        const Vec2 RIM_FROM[] = {{45.0F, -78.0F}, {90.0F, 0.0F},  {45.0F, 78.0F},
                                 {-45.0F, 78.0F}, {-90.0F, 0.0F}, {-45.0F, -78.0F}};
        constexpr f32 SPIKE_START[] = {1.1F, 1.15F, 1.3F};

        f32 Progress(f32 time, f32 start, f32 end)
        {
            return std::clamp((time - start) / (end - start), 0.0F, 1.0F);
        }

        f32 EaseOut(f32 progress)
        {
            const f32 left = 1.0F - progress;
            return 1.0F - left * left * left;
        }

        f32 Tone(f32 time, f32 hertz)
        {
            return std::sin(2.0F * std::numbers::pi_v<f32> * hertz * time);
        }

        f32 Chime(f32 since)
        {
            if (since < 0.0F)
            {
                return 0.0F;
            }

            const f32 ring = 0.22F * Tone(since, 523.25F) + 0.14F * Tone(since, 783.99F) +
                             0.09F * Tone(since, 1046.5F) + 0.05F * Tone(since, 2093.0F) * std::exp(-4.0F * since);
            const f32 thud = 0.3F * Tone(since, 82.41F) * std::exp(-6.0F * since);
            return ring * Progress(since, 0.0F, 0.008F) * std::exp(-2.2F * since) + thud;
        }

        std::vector<f32> SoundSamples()
        {
            std::vector<f32> samples(static_cast<usize>(SOUND_SECONDS * static_cast<f32>(SOUND_RATE)));
            for (usize at = 0; at < samples.size(); ++at)
            {
                const f32 time = static_cast<f32>(at) / static_cast<f32>(SOUND_RATE);
                const f32 swell = Progress(time, 0.0F, CHIME_SECONDS);
                const f32 rise =
                    0.22F * swell * swell * (1.0F - Progress(time, CHIME_SECONDS, 1.5F)) * Tone(time, 110.0F);
                const f32 fade = 1.0F - Progress(time, 2.4F, SOUND_SECONDS);
                samples[at] = (rise + Chime(time - CHIME_SECONDS)) * fade;
            }

            return samples;
        }

        struct Painter
        {
        public:
            renderer::Renderer& Renderer;
            std::span<const u32> Images;
            f32 Time = 0.0F;
            f32 Scale = 1.0F;
            Vec2 Origin{0.0F, 0.0F};
            f32 Drift = 1.0F;
            f32 Fade = 1.0F;

            void Draw(usize image, renderer::ImagePlacement placement) const
            {
                const Vec2 middle = STAGE * 0.5F;
                placement.Centre = Origin + (middle + (placement.Centre - middle) * Drift) * Scale;
                placement.Size *= Drift * Scale;
                placement.Opacity *= Fade;
                Renderer.DrawImage(Images[image], placement);
            }
        };

        f32 Snap(f32 time)
        {
            constexpr f32 dip = 0.035F;
            return 1.0F - dip * (Progress(time, 1.0F, 1.1F) - EaseOut(Progress(time, 1.1F, 1.4F)));
        }

        f32 GlowOpacity(f32 time)
        {
            return 0.25F * Progress(time, 0.0F, 1.0F) + 0.75F * Progress(time, 1.0F, 1.35F) -
                   0.5F * Progress(time, 1.35F, 2.05F);
        }

        void DrawEmblem(const Painter& painter)
        {
            const f32 time = painter.Time;
            const f32 snap = Snap(time);
            const Vec2 full = Vec2{EMBLEM_SIZE, EMBLEM_SIZE} * snap;
            const f32 face = Progress(time, 0.0F, 0.6F);
            painter.Draw(GLOW, {.Centre = EMBLEM_CENTRE, .Size = {GLOW_SIZE, GLOW_SIZE}, .Opacity = GlowOpacity(time)});
            painter.Draw(FACE, {.Centre = EMBLEM_CENTRE, .Size = full * (0.92F + 0.08F * face), .Opacity = face});
            for (usize piece = 0; piece < std::size(RIM_FROM); ++piece)
            {
                const f32 start = 0.07F * static_cast<f32>(piece);
                const f32 landed = EaseOut(Progress(time, start, start + 0.45F));
                const Vec2 offset = RIM_FROM[piece] * (0.45F * EMBLEM_UNIT * (1.0F - landed));
                painter.Draw(RIM + piece, {.Centre = EMBLEM_CENTRE + offset,
                                           .Size = full,
                                           .Degrees = 14.0F * (1.0F - landed),
                                           .Opacity = landed});
            }
        }

        void DrawSpikes(const Painter& painter)
        {
            const f32 snap = Snap(painter.Time);
            for (usize spike = 0; spike < std::size(SPIKE_START); ++spike)
            {
                const f32 start = SPIKE_START[spike];
                const f32 risen = Progress(painter.Time, start, start + 0.28F);
                if (risen <= 0.0F)
                {
                    continue;
                }

                const f32 settled = Progress(painter.Time, start + 0.28F, start + 0.4F);
                const f32 stretch = 1.07F * EaseOut(risen) - 0.07F * settled;
                const Vec2 centre = EMBLEM_CENTRE + Vec2{0.0F, SPIKE_BASE * (1.0F - stretch) * snap};
                painter.Draw(SPIKE + spike,
                             {.Centre = centre, .Size = Vec2{EMBLEM_SIZE, EMBLEM_SIZE * stretch} * snap});
            }
        }

        void DrawSweep(const Painter& painter)
        {
            const f32 progress = (painter.Time - 2.3F) / 0.8F;
            if (progress < 0.0F || progress >= 1.0F)
            {
                return;
            }

            const usize frame = static_cast<usize>(progress * static_cast<f32>(SWEEP_FRAMES));
            painter.Draw(SWEEP + std::min(frame, SWEEP_FRAMES - 1),
                         {.Centre = EMBLEM_CENTRE, .Size = {EMBLEM_SIZE, EMBLEM_SIZE}});
        }

        void DrawNamePart(const Painter& painter, f32 top, f32 bottom, f32 shown, f32 rise)
        {
            if (shown <= 0.0F)
            {
                return;
            }

            const f32 middle = NAME_CENTRE.y + NAME_SIZE.y * ((top + bottom) * 0.5F - 0.5F);
            painter.Draw(NAME, {.Centre = {NAME_CENTRE.x, middle + rise * (1.0F - shown)},
                                .Size = {NAME_SIZE.x, NAME_SIZE.y * (bottom - top)},
                                .Opacity = shown,
                                .Top = top,
                                .Bottom = bottom});
        }

        void DrawFrame(renderer::Renderer& renderer, std::span<const u32> images, f32 time)
        {
            const Vec2 screen = renderer.ScreenSize();
            const f32 scale = std::min(screen.x / STAGE.x, screen.y / STAGE.y);
            const Painter painter{.Renderer = renderer,
                                  .Images = images,
                                  .Time = time,
                                  .Scale = scale,
                                  .Origin = (screen - STAGE * scale) * 0.5F,
                                  .Drift =
                                      1.0F + 0.025F * Progress(time, 2.7F, 4.4F) + 0.015F * Progress(time, 4.4F, 5.0F),
                                  .Fade = 1.0F - Progress(time, 4.4F, 5.0F)};
            renderer.DrawRect({0.0F, 0.0F}, screen, BACKGROUND);
            DrawEmblem(painter);
            DrawSpikes(painter);
            DrawSweep(painter);
            DrawNamePart(painter, 0.0F, NAME_SPLIT, EaseOut(Progress(time, 1.6F, 2.3F)), 10.0F);
            DrawNamePart(painter, NAME_SPLIT, 1.0F, EaseOut(Progress(time, 1.9F, 2.6F)), 8.0F);
        }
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
            return std::make_unique<Splash>(std::move(game));
        }
        else
        {
            return game;
        }
    }

    Splash::Splash(std::unique_ptr<application::Game> game) : Game(std::move(game)) {}

    renderer::GameShaders Splash::Shaders() const
    {
        return Game->Shaders();
    }

    void Splash::OnStart(application::GameContext& context)
    {
        BFROST_LOG_INFO(Engine, "splash shown marker={}", SPLASH_MARKER);
        for (const std::span<const unsigned char> png : SPLASH_ART)
        {
            Images.push_back(context.Renderer.AddImage(png));
        }

        Sound = context.Audio.Add(SoundSamples(), SOUND_RATE);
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

        DrawFrame(context.Renderer, Images, static_cast<f32>(Microseconds) / 1'000'000.0F);
    }

}  // namespace bfrost::runtime
