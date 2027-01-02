#pragma once

#include <application/hud.h>
#include <application/inputActions.h>
#include <application/modelLibrary.h>
#include <renderer/renderer.h>

#include <assets/assetPack.h>
#include <audio/audio.h>
#include <world/world.h>

#include <string_view>

namespace bfrost::application
{

    struct GameContext
    {
    public:
        world::World& World;
        InputActions& Input;
        renderer::Renderer& Renderer;
        audio::Audio& Audio;
        const assets::AssetPack& Assets;
        renderer::Camera Camera;
        ModelLibrary& Models;
    };

    class Game
    {
    public:
        Game() = default;
        virtual ~Game() = default;

        Game(Game&&) = delete;

        virtual renderer::GameShaders Shaders() const
        {
            return {};
        }

        virtual std::string_view Font() const
        {
            return {};
        }

        virtual void OnStart(GameContext& context) = 0;
        virtual void OnUpdate(GameContext& context, f32 seconds) = 0;

        virtual void OnStop(GameContext&) {}

        virtual void OnDrawOverlay(GameContext&) {}

        virtual void OnDrawHud(Hud&) {}
    };

    std::unique_ptr<Game> CreateGame();

}  // namespace bfrost::application
