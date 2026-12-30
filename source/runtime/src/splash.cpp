#include "splash.h"

#include "splashSound.h"
#include "splashTimeline.h"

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
        constexpr u64 DURATION_MICROSECONDS = static_cast<u64>(END_AT * 1'000'000.0F);
        constexpr f32 MAX_STEP_SECONDS = 0.1F;

        constexpr Color BACKGROUND{3, 6, 11, 255};
        const Vec2 STAGE{640.0F, 360.0F};
        const Vec2 EMBLEM_CENTRE{320.0F, 141.8F};
        constexpr f32 EMBLEM_SIZE = 167.3F;
        constexpr f32 EMBLEM_UNIT = EMBLEM_SIZE / 200.0F;
        constexpr f32 SPIKE_BASE = 78.0F * EMBLEM_UNIT;
        constexpr f32 ASSEMBLY_ZOOM = 1.3F;
        constexpr f32 GLOW_SIZE = 592.0F;
        const Vec2 NAME_CENTRE{320.0F, 274.1F};
        const Vec2 NAME_SIZE{401.8F, 87.1F};
        constexpr f32 NAME_SPLIT = 0.627F;
        constexpr u32 MOTES = 36;

        constexpr usize FACE = 0;
        constexpr usize RIM = 1;
        constexpr usize SPIKE = 7;
        constexpr usize GLOW = 10;
        constexpr usize NAME = 11;
        constexpr usize SWEEP = 12;
        constexpr usize SWEEP_FRAMES = 12;

        const Vec2 RIM_FROM[] = {{45.0F, -78.0F}, {90.0F, 0.0F},  {45.0F, 78.0F},
                                 {-45.0F, 78.0F}, {-90.0F, 0.0F}, {-45.0F, -78.0F}};

        f32 EaseOut(f32 progress)
        {
            const f32 left = 1.0F - progress;
            return 1.0F - left * left * left * left;
        }

        f32 EaseInOut(f32 progress)
        {
            return progress * progress * (3.0F - 2.0F * progress);
        }

        f32 Overshoot(f32 progress)
        {
            constexpr f32 pull = 1.7F;
            const f32 left = progress - 1.0F;
            return 1.0F + (pull + 1.0F) * left * left * left + pull * left * left;
        }

        f32 Flash(f32 time, f32 at, f32 seconds)
        {
            return time < at ? 0.0F : 1.0F - EaseOut(Progress(time, at, at + seconds));
        }

        struct Painter
        {
        public:
            renderer::Renderer& Renderer;
            std::span<const u32> Images;
            f32 Time = 0.0F;
            f32 Scale = 1.0F;
            Vec2 Origin{0.0F, 0.0F};
            f32 Push = 1.0F;
            f32 Fade = 1.0F;
            Vec2 Anchor{0.0F, 0.0F};
            f32 Zoom = 1.0F;

            void Draw(usize image, renderer::ImagePlacement placement) const
            {
                const Vec2 middle = STAGE * 0.5F;
                placement.Centre = Origin + (middle + (placement.Centre - middle) * Push) * Scale;
                placement.Size *= Push * Scale;
                placement.Opacity *= Fade;
                Renderer.DrawImage(Images[image], placement);
            }

            void DrawOnEmblem(usize image, renderer::ImagePlacement placement) const
            {
                placement.Centre = Anchor + (placement.Centre - EMBLEM_CENTRE) * Zoom;
                placement.Size *= Zoom;
                Draw(image, placement);
            }
        };

        f32 Punch(f32 time)
        {
            return 1.0F - 0.06F * Flash(time, LOCK_AT, 0.35F) - 0.04F * Flash(time, IMPACT_AT, 0.3F);
        }

        f32 Unit(u32 seed)
        {
            return static_cast<f32>((seed * 2'654'435'761U) >> 16U) / 65'536.0F;
        }

        void DrawMotes(const Painter& painter)
        {
            for (u32 mote = 0; mote < MOTES; ++mote)
            {
                const f32 depth = 0.35F + 0.65F * Unit(mote * 3U + 1U);
                const f32 rise = painter.Time * (6.0F + 22.0F * depth);
                const Vec2 start{STAGE.x * Unit(mote * 5U + 2U), STAGE.y * Unit(mote * 7U + 3U)};
                const Vec2 at{start.x + 6.0F * std::sin(painter.Time * depth + static_cast<f32>(mote)),
                              std::fmod(start.y - rise + STAGE.y * 2.0F, STAGE.y)};
                const Vec2 middle = STAGE * 0.5F;
                const f32 parallax = 1.0F + (painter.Push - 1.0F) * depth * 2.0F;
                const f32 size = 4.0F + 14.0F * depth * depth;
                painter.Draw(GLOW, {.Centre = middle + (at - middle) * parallax,
                                    .Size = {size, size},
                                    .Opacity = Progress(painter.Time, 0.0F, 0.8F)});
            }
        }

        void DrawGlow(const Painter& painter)
        {
            const f32 time = painter.Time;
            const f32 opacity = 0.35F * Progress(time, 0.0F, 1.0F) + 0.15F * Progress(time, LOCK_AT, IMPACT_AT) +
                                0.5F * (Flash(time, LOCK_AT, 0.6F) + Flash(time, IMPACT_AT, 0.9F));
            const Vec2 drift{36.0F * std::sin(time * 1.3F), 12.0F * std::cos(time * 0.9F)};
            const f32 size = GLOW_SIZE * (0.9F + 0.1F * std::sin(time * 1.7F));
            painter.DrawOnEmblem(
                GLOW, {.Centre = EMBLEM_CENTRE + drift, .Size = {size, size}, .Opacity = std::min(opacity, 1.0F)});
        }

        void DrawBloom(const Painter& painter)
        {
            const f32 flash = Flash(painter.Time, LOCK_AT, 0.45F) + Flash(painter.Time, IMPACT_AT, 0.6F);
            painter.DrawOnEmblem(GLOW, {.Centre = EMBLEM_CENTRE,
                                        .Size = {GLOW_SIZE * 0.6F, GLOW_SIZE * 0.6F},
                                        .Opacity = std::min(flash, 1.0F)});
        }

        void DrawRimPiece(const Painter& painter, usize piece, f32 progress, f32 opacity)
        {
            const f32 left = 1.0F - EaseOut(progress);
            const f32 size = EMBLEM_SIZE * (1.0F + 1.8F * left) * Punch(painter.Time);
            painter.DrawOnEmblem(RIM + piece, {.Centre = EMBLEM_CENTRE + RIM_FROM[piece] * (0.3F * EMBLEM_UNIT * left),
                                               .Size = {size, size},
                                               .Degrees = -55.0F * left,
                                               .Opacity = opacity});
        }

        void DrawRim(const Painter& painter)
        {
            const Vec2 full = Vec2{EMBLEM_SIZE, EMBLEM_SIZE} * Punch(painter.Time);
            const f32 face = EaseOut(Progress(painter.Time, 0.5F, LOCK_AT));
            painter.DrawOnEmblem(FACE, {.Centre = EMBLEM_CENTRE, .Size = full * (0.5F + 0.5F * face), .Opacity = face});
            for (usize piece = 0; piece < std::size(RIM_FROM); ++piece)
            {
                const f32 start = RIM_START + RIM_STEP * static_cast<f32>(piece);
                const f32 progress = Progress(painter.Time, start, start + RIM_SECONDS);
                if (progress > 0.0F && progress < 0.6F)
                {
                    DrawRimPiece(painter, piece, progress - 0.06F, 0.25F);
                }

                DrawRimPiece(painter, piece, progress, Progress(progress, 0.0F, 0.3F));
            }
        }

        void DrawRing(const Painter& painter)
        {
            const f32 progress = Progress(painter.Time, LOCK_AT, LOCK_AT + 0.55F);
            if (progress <= 0.0F || progress >= 1.0F)
            {
                return;
            }

            const f32 size = EMBLEM_SIZE * (1.0F + 0.9F * EaseOut(progress));
            for (usize piece = 0; piece < std::size(RIM_FROM); ++piece)
            {
                painter.DrawOnEmblem(RIM + piece, {.Centre = EMBLEM_CENTRE,
                                                   .Size = {size, size},
                                                   .Opacity = 0.3F * (1.0F - progress) * (1.0F - progress)});
            }
        }

        void DrawSpikes(const Painter& painter)
        {
            const f32 punch = Punch(painter.Time);
            for (usize spike = 0; spike < std::size(SPIKE_START); ++spike)
            {
                const f32 start = SPIKE_START[spike];
                const f32 progress = Progress(painter.Time, start, start + SPIKE_SECONDS);
                if (progress <= 0.0F)
                {
                    continue;
                }

                const f32 stretch = Overshoot(progress);
                const Vec2 centre = EMBLEM_CENTRE + Vec2{0.0F, SPIKE_BASE * (1.0F - stretch) * punch};
                painter.DrawOnEmblem(SPIKE + spike, {.Centre = centre,
                                                     .Size = Vec2{EMBLEM_SIZE, EMBLEM_SIZE * stretch} * punch,
                                                     .Opacity = Progress(progress, 0.0F, 0.4F)});
            }
        }

        void DrawSweepFrame(const Painter& painter, usize frame, f32 opacity)
        {
            painter.DrawOnEmblem(SWEEP + std::min(frame, SWEEP_FRAMES - 1),
                                 {.Centre = EMBLEM_CENTRE, .Size = {EMBLEM_SIZE, EMBLEM_SIZE}, .Opacity = opacity});
        }

        void DrawSweep(const Painter& painter)
        {
            const f32 progress = (painter.Time - SWEEP_AT) / SWEEP_SECONDS;
            if (progress < 0.0F || progress >= 1.0F)
            {
                return;
            }

            const f32 position = EaseInOut(progress) * static_cast<f32>(SWEEP_FRAMES - 1);
            const usize frame = static_cast<usize>(position);
            const f32 blend = position - static_cast<f32>(frame);
            DrawSweepFrame(painter, frame, 1.0F - blend);
            DrawSweepFrame(painter, frame + 1, blend);
        }

        void DrawName(const Painter& painter)
        {
            const f32 name = EaseOut(Progress(painter.Time, NAME_AT, NAME_AT + 0.6F));
            const f32 top = NAME_CENTRE.y - NAME_SIZE.y * 0.5F;
            const f32 baseline = top + NAME_SIZE.y * NAME_SPLIT;
            if (name > 0.0F)
            {
                const f32 grow = 1.12F - 0.12F * name;
                const f32 height = NAME_SIZE.y * NAME_SPLIT * name;
                painter.Draw(NAME, {.Centre = {NAME_CENTRE.x, baseline - height * grow * 0.5F},
                                    .Size = {NAME_SIZE.x * grow, height * grow},
                                    .Opacity = std::min(name * 2.0F, 1.0F),
                                    .Top = 0.0F,
                                    .Bottom = NAME_SPLIT * name});
            }

            const f32 subtitle = EaseOut(Progress(painter.Time, SUBTITLE_AT, SUBTITLE_AT + 0.6F));
            if (subtitle > 0.0F)
            {
                const f32 grow = 1.25F - 0.25F * subtitle;
                const f32 height = NAME_SIZE.y * (1.0F - NAME_SPLIT);
                painter.Draw(NAME, {.Centre = {NAME_CENTRE.x, baseline + height * 0.5F},
                                    .Size = {NAME_SIZE.x * grow, height * grow},
                                    .Opacity = subtitle,
                                    .Top = NAME_SPLIT,
                                    .Bottom = 1.0F});
            }
        }

        void DrawFrame(renderer::Renderer& renderer, std::span<const u32> images, f32 time)
        {
            const Vec2 screen = renderer.ScreenSize();
            const f32 scale = std::min(screen.x / STAGE.x, screen.y / STAGE.y);
            const f32 leaving = Progress(time, EXIT_AT, END_AT);
            const f32 settle = EaseInOut(Progress(time, 2.0F, 2.7F));
            const Vec2 assembly = STAGE * 0.5F;
            const Painter painter{.Renderer = renderer,
                                  .Images = images,
                                  .Time = time,
                                  .Scale = scale,
                                  .Origin = (screen - STAGE * scale) * 0.5F,
                                  .Push =
                                      1.0F + 0.04F * Progress(time, 2.7F, EXIT_AT) + 0.9F * leaving * leaving * leaving,
                                  .Fade = 1.0F - Progress(time, EXIT_AT + 0.1F, END_AT - 0.1F),
                                  .Anchor = assembly + (EMBLEM_CENTRE - assembly) * settle,
                                  .Zoom = ASSEMBLY_ZOOM + (1.0F - ASSEMBLY_ZOOM) * settle};
            Color cover = BACKGROUND;
            cover.A = static_cast<u8>(255.0F * (1.0F - EaseInOut(Progress(time, EXIT_AT + 0.2F, END_AT))));
            renderer.DrawRect({0.0F, 0.0F}, screen, cover);
            DrawGlow(painter);
            DrawMotes(painter);
            DrawRim(painter);
            DrawRing(painter);
            DrawSpikes(painter);
            DrawSweep(painter);
            DrawName(painter);
            DrawBloom(painter);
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

        Sound = context.Audio.Add(SplashSoundSamples(), SPLASH_SOUND_RATE);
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
