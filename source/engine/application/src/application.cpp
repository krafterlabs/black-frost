#include <application/application.h>
#include <platform/mainLoop.h>

#include <algorithm>
#include <utility>

namespace bfrost::application
{
    Application::Application(Services services, std::unique_ptr<application::Game> game, f32 maxFrameSeconds)
        : Window(std::move(services.Window)),
          Renderer(std::move(services.Renderer)),
          Audio(std::move(services.Audio)),
          Assets(std::move(services.Assets)),
          Game(std::move(game)),
          MaxFrameSeconds(maxFrameSeconds)
    {
        Renderer->SetShaders(Game->Shaders());
        if (const std::string_view font = Game->Font(); !font.empty())
        {
            Renderer->SetFont(Assets.Find(font));
        }

        Game->OnStart(Context);
        LastMicroseconds = Window->Microseconds();
    }

    bool Application::Frame()
    {
        if (!Window->PumpEvents())
        {
            return false;
        }

        const u64 now = Window->Microseconds();
        const u64 elapsed = now - LastMicroseconds;
        LastMicroseconds = now;

        Input.Read(*Window);
        Game->OnUpdate(Context, std::min(static_cast<f32>(elapsed) / 1'000'000.0F, MaxFrameSeconds));
        World.ApplyDeferred();
        Audio->Update();

        Renderer->BeginFrame(Context.Camera);
        DrawWorld();
        Renderer->EndWorld();
        Game->OnDrawOverlay(Context);
        Game->OnDrawHud(Overlay);
        Renderer->EndFrame();
        return true;
    }

    void Application::DrawWorld()
    {
        World.Each<Transform, world::Shape>(
            [this](world::EntityId, const Transform& transform, const world::Shape& shape)
            {
                if (shape.IsHidden)
                {
                    return;
                }

                if (shape.Model.Index == 0)
                {
                    Renderer->DrawBox(transform, shape.Tint);
                }
                else
                {
                    Renderer->DrawMesh(shape.Model.Index, transform);
                }
            });
    }

    void Application::Run()
    {
        platform::RunMainLoop(Step, this);
    }

    bool Application::Step(void* application)
    {
        return static_cast<Application*>(application)->Frame();
    }

}  // namespace bfrost::application
