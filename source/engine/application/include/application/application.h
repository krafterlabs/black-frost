#pragma once

#include <application/debugWindow.h>
#include <application/editorWindow.h>
#include <application/game.h>
#include <platform/window.h>
#include <renderer/renderer.h>

#include <assets/assetPack.h>
#include <audio/audio.h>
#include <world/world.h>

#include <memory>

namespace bfrost::application
{
    class RunTrace;
    struct TracedState;

    struct Services
    {
    public:
        std::unique_ptr<platform::Window> Window;
        std::unique_ptr<renderer::Renderer> Renderer;
        std::unique_ptr<audio::Audio> Audio;
        assets::AssetPack Assets;
        std::unique_ptr<DebugWindow> Debug = nullptr;
        std::unique_ptr<EditorWindow> Editor = nullptr;
    };

    class Application
    {
    public:
        static constexpr f32 DEFAULT_MAX_FRAME_SECONDS = 0.1F;

        Application(Services services, std::unique_ptr<application::Game> game,
                    f32 maxFrameSeconds = DEFAULT_MAX_FRAME_SECONDS);

        Application(Application&&) = delete;
        ~Application();

        bool Frame();
        void Run();

    private:
        static bool Step(void* application);

        TracedState Traced(u64 now) const;
        void DrawWorld();
        void DrawDebug(u64 frameStart, u64 elapsed);
        void DrawEditor(u32 picture, u64 elapsed);
        DebugPointer ReadPointer() const;

    private:
        std::unique_ptr<platform::Window> Window;
        std::unique_ptr<renderer::Renderer> Renderer;
        std::unique_ptr<audio::Audio> Audio;
        assets::AssetPack Assets;
        std::unique_ptr<application::Game> Game;
        std::unique_ptr<DebugWindow> Debug;
        std::unique_ptr<EditorWindow> Editor;
        std::unique_ptr<RunTrace> Trace;
        world::World World;
        InputActions Input;
        ModelLibrary Models{*Renderer, Assets};
        Hud Overlay{*Renderer};
        GameContext Context{World, Input, *Renderer, *Audio, Assets, {}, Models};
        ActionId DebugToggle;
        u64 LastMicroseconds = 0;
        u64 StartMicroseconds = 0;
        f32 MaxFrameSeconds;
        bool IsDebugShown = true;
        bool IsPointerTaken = false;
        bool IsKeyboardTaken = false;
    };

}  // namespace bfrost::application
