#include "runTrace.h"

#include <application/application.h>
#include <platform/mainLoop.h>
#include <platform/process.h>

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
          Debug(std::move(services.Debug)),
          Editor(std::move(services.Editor)),
          Trace(std::make_unique<RunTrace>()),
          MaxFrameSeconds(maxFrameSeconds)
    {
        const u64 loadStart = Window->Microseconds();
        Renderer->SetShaders(Game->Shaders());
        if (const std::string_view font = Game->Font(); !font.empty())
        {
            Renderer->SetFont(Assets.Find(font));
        }

        if (Debug)
        {
            DebugToggle = Input.AddButton({platform::Button::Grave});
        }

        Game->OnStart(Context);
        LastMicroseconds = Window->Microseconds();
        StartMicroseconds = LastMicroseconds;
        Trace->Start(Traced(LastMicroseconds), LastMicroseconds - loadStart, World.Size());
    }

    Application::~Application()
    {
        Trace->End();
    }

    TracedState Application::Traced(u64 now) const
    {
        return {.Microseconds = now,
                .Screen = Renderer->ScreenSize(),
                .IsFocused = Window->IsFocused(),
                .IsCursorCaptured = Input.IsCursorCaptured()};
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

        Input.Read(*Window, IsPointerTaken, IsKeyboardTaken);
        Trace->Frame(Traced(now), static_cast<u64>(MaxFrameSeconds * 1'000'000.0F));
        if (Input.WasPressed(DebugToggle))
        {
            IsDebugShown = !IsDebugShown;
        }

        Game->OnUpdate(Context, std::min(static_cast<f32>(elapsed) / 1'000'000.0F, MaxFrameSeconds));
        World.ApplyDeferred();
        Audio->Update();

        const u32 picture = Editor ? Renderer->SetPicture(Editor->PictureSize(Renderer->ScreenSize())) : 0;
        Renderer->BeginFrame(Context.Camera);
        DrawWorld();
        Renderer->EndWorld();
        Game->OnDrawOverlay(Context);
        Game->OnDrawHud(Overlay);
        DrawDebug(now, elapsed);
        DrawEditor(picture, elapsed);
        Renderer->EndFrame();
        return true;
    }

    void Application::DrawDebug(u64 frameStart, u64 elapsed)
    {
        if (!Debug || !IsDebugShown)
        {
            IsPointerTaken = false;
            return;
        }

        const DebugReport report{.FrameSeconds = static_cast<f32>(elapsed) / 1'000'000.0F,
                                 .BuildSeconds = static_cast<f32>(Window->Microseconds() - frameStart) / 1'000'000.0F,
                                 .UptimeMicroseconds = frameStart - StartMicroseconds,
                                 .PeakMemoryBytes = platform::PeakMemoryBytes(),
                                 .Entities = World.Size(),
                                 .Graphics = Renderer->Stats(),
                                 .Backend = Renderer->Backend(),
                                 .Screen = Renderer->ScreenSize(),
                                 .Camera = Context.Camera.Position};
        IsPointerTaken = Debug->Draw(report, ReadPointer(), *Renderer);
    }

    void Application::DrawEditor(u32 picture, u64 elapsed)
    {
        if (!Editor)
        {
            return;
        }

        Renderer->EndPicture();
        IsPointerTaken = Editor->Draw(World, picture, ReadPointer(), Renderer->ScreenSize(),
                                      static_cast<f32>(elapsed) / 1'000'000.0F, *Renderer);
        IsKeyboardTaken = Editor->IsTyping();
    }

    DebugPointer Application::ReadPointer() const
    {
        return {.At = Window->MousePosition(),
                .Wheel = Window->MouseWheel(),
                .IsDown = Window->IsDown(platform::Button::MouseLeft),
                .IsAvailable = Window->IsFocused() && !Input.IsCursorCaptured(),
                .Typed = Window->Typed(),
                .IsErasing = Window->IsDown(platform::Button::Backspace)};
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
