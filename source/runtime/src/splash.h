#pragma once

#include <application/game.h>

#include <memory>
#include <span>

namespace bfrost::runtime
{

    class Splash final : public application::Game
    {
    public:
        Splash(std::unique_ptr<application::Game> game, std::span<const std::span<const unsigned char>> frames,
               std::span<const unsigned char> wave);

        renderer::GameShaders Shaders() const override;
        void OnStart(application::GameContext& context) override;
        void OnUpdate(application::GameContext& context, f32 seconds) override;
        void OnDrawOverlay(application::GameContext& context) override;
        void OnDrawHud(application::Hud& hud) override;

    private:
        usize Frame() const;

    private:
        std::unique_ptr<application::Game> Game;
        std::span<const std::span<const unsigned char>> Frames;
        std::span<const unsigned char> Wave;
        u32 Image = 0;
        u32 Sound = 0;
        usize Shown = 0;
        u64 Microseconds = 0;
        bool HasSounded = false;
        bool IsShowing = true;
    };

    std::unique_ptr<application::Game> AddSplash(std::unique_ptr<application::Game> game);

}  // namespace bfrost::runtime
