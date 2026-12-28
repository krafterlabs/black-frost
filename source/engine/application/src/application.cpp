#include <application/application.h>
#include <platform/mainLoop.h>

#include <utility>

namespace bfrost::application {

    Application::Application(std::unique_ptr<platform::Window> window, std::unique_ptr<renderer::Renderer> renderer,
                             std::unique_ptr<Game> game, f32 deadZone)
        : HostWindow(std::move(window)),
          SceneRenderer(std::move(renderer)),
          ActiveGame(std::move(game)),
          Input(deadZone) {
        ActiveGame->OnStart(Context);
        LastMicroseconds = HostWindow->Microseconds();
    }

    bool Application::Frame() {
        if (!HostWindow->PumpEvents()) {
            return false;
        }

        const u64 now = HostWindow->Microseconds();
        const u64 elapsed = now - LastMicroseconds;
        LastMicroseconds = now;

        Input.Read(*HostWindow);
        ActiveGame->OnUpdate(Context, static_cast<f32>(elapsed) / 1'000'000.0F);

        SceneRenderer->BeginFrame(Context.Background, Context.SceneCamera);
        SceneWorld.Each<Transform, scene::Shape>(
            [this](scene::EntityId, const Transform& transform, const scene::Shape& shape) {
                SceneRenderer->DrawBox(transform, shape.Tint);
            });
        SceneRenderer->EndFrame();
        return true;
    }

    void Application::Run() {
        platform::RunMainLoop(Step, this);
    }

    bool Application::Step(void* application) {
        return static_cast<Application*>(application)->Frame();
    }

}  // namespace bfrost::application
