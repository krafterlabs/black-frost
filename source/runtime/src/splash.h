#pragma once

#include <application/game.h>

#include <memory>
#include <vector>

namespace bfrost::runtime
{

    class Splash final : public application::Game
    {
    public:
        explicit Splash(std::unique_ptr<application::Game> game);

        renderer::GameShaders Shaders() const override;
        void OnStart(application::GameContext& context) override;
        void OnUpdate(application::GameContext& context, f32 seconds) override;
        void OnDrawOverlay(application::GameContext& context) override;
        void OnDrawHud(application::Hud& hud) override;

    private:
        std::unique_ptr<application::Game> Game;
        std::vector<u32> Images;
        u32 Sound = 0;
        bool HasSounded = false;
        u64 Microseconds = 0;
        bool IsShowing = true;
    };

    std::unique_ptr<application::Game> AddSplash(std::unique_ptr<application::Game> game);

}  // namespace bfrost::runtime
