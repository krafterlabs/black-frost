#pragma once

#include <application/game.h>
#include <platform/window.h>
#include <renderer/renderer.h>

#include <assets/assetPack.h>
#include <audio/audio.h>
#include <world/world.h>

#include <memory>

namespace bfrost::application
{
    struct Services
    {
    public:
        std::unique_ptr<platform::Window> Window;
        std::unique_ptr<renderer::Renderer> Renderer;
        std::unique_ptr<audio::Audio> Audio;
        assets::AssetPack Assets;
    };

    class Application
    {
    public:
        static constexpr f32 DEFAULT_MAX_FRAME_SECONDS = 0.1F;

        Application(Services services, std::unique_ptr<application::Game> game,
                    f32 maxFrameSeconds = DEFAULT_MAX_FRAME_SECONDS);

        Application(Application&&) = delete;

        bool Frame();
        void Run();

    private:
        static bool Step(void* application);

        void DrawWorld();

    private:
        std::unique_ptr<platform::Window> Window;
        std::unique_ptr<renderer::Renderer> Renderer;
        std::unique_ptr<audio::Audio> Audio;
        assets::AssetPack Assets;
        std::unique_ptr<application::Game> Game;
        world::World World;
        InputActions Input;
        ModelLibrary Models{*Renderer, Assets};
        Hud Overlay{*Renderer};
        GameContext Context{World, Input, *Renderer, *Audio, Assets, {}, Models};
        u64 LastMicroseconds = 0;
        f32 MaxFrameSeconds;
    };

}  // namespace bfrost::application
