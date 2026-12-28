#pragma once

#include <application/game.h>
#include <platform/window.h>
#include <renderer/renderer.h>
#include <scene/world.h>

#include <memory>

namespace bfrost::application {

    class Application {
    public:
        Application(std::unique_ptr<platform::Window> window, std::unique_ptr<renderer::Renderer> renderer,
                    std::unique_ptr<Game> game, f32 deadZone = InputActions::DEFAULT_DEAD_ZONE);
        ~Application() = default;

        Application(const Application&) = delete;
        Application& operator=(const Application&) = delete;
        Application(Application&&) = delete;
        Application& operator=(Application&&) = delete;

        [[nodiscard]] bool Frame();
        void Run();

    private:
        static bool Step(void* application);

    private:
        std::unique_ptr<platform::Window> HostWindow;
        std::unique_ptr<renderer::Renderer> SceneRenderer;
        std::unique_ptr<Game> ActiveGame;
        scene::World SceneWorld;
        InputActions Input;
        GameContext Context{SceneWorld, Input, {}, {}};
        u64 LastMicroseconds = 0;
    };

}  // namespace bfrost::application
