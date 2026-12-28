#pragma once

#include <application/inputActions.h>
#include <renderer/renderer.h>
#include <scene/world.h>

namespace bfrost::application {

    struct GameContext {
    public:
        scene::World& SceneWorld;
        InputActions& Input;
        Color Background;
        renderer::Camera SceneCamera;
    };

    class Game {
    public:
        Game() = default;
        virtual ~Game() = default;

        Game(const Game&) = delete;
        Game& operator=(const Game&) = delete;
        Game(Game&&) = delete;
        Game& operator=(Game&&) = delete;

        virtual void OnStart(GameContext& context) = 0;
        virtual void OnUpdate(GameContext& context, f32 seconds) = 0;
    };

}  // namespace bfrost::application
