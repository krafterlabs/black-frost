#include "runTrace.h"

#include <application/application.h>
#include <platform/mainLoop.h>
#include <platform/process.h>

#include <algorithm>
#include <array>
#include <utility>

namespace bfrost::application
{
    Application::Application(Services services, std::unique_ptr<application::Game> game, f32 maxFrameSeconds)
        : Window(std::move(services.Window)),
          Renderer(std::move(services.Renderer)),
          Audio(std::move(services.Audio)),
          Assets(std::move(services.Assets)),
          Game(std::move(game)),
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
        const f32 seconds = std::min(static_cast<f32>(elapsed) / 1'000'000.0F, MaxFrameSeconds);
        if (const std::optional<f32> step = Editor ? Editor->UpdateSeconds(seconds) : std::optional<f32>{seconds})
        {
            Game->OnUpdate(Context, *step);
            World.ApplyDeferred();
            Audio->Update();
        }
        else
        {
            Input.SetCursorCaptured(false);
        }

        const u32 picture = Editor ? Renderer->SetPicture(Editor->PictureSize(Renderer->ScreenSize())) : 0;
        const std::optional<renderer::Camera> view = Editor ? Editor->ViewCamera(Context.Camera) : std::nullopt;
        if (view)
        {
            Input.SetCursorCaptured(false);
        }

        Renderer->BeginFrame(view.value_or(Context.Camera));
        DrawWorld();
        Renderer->EndWorld();
        if (!view)
        {
            Game->OnDrawOverlay(Context);
            Game->OnDrawHud(Overlay);
        }

        DrawEditor(view.value_or(Context.Camera), picture, now, elapsed);
        Renderer->EndFrame();
        return !IsQuitWanted;
    }

    void Application::DrawEditor(const renderer::Camera& camera, u32 picture, u64 frameStart, u64 elapsed)
    {
        if (!Editor)
        {
            return;
        }

        Renderer->EndPicture();
        const DebugReport report{.FrameSeconds = static_cast<f32>(elapsed) / 1'000'000.0F,
                                 .BuildSeconds = static_cast<f32>(Window->Microseconds() - frameStart) / 1'000'000.0F,
                                 .UptimeMicroseconds = frameStart - StartMicroseconds,
                                 .PeakMemoryBytes = platform::PeakMemoryBytes(),
                                 .Entities = World.Size(),
                                 .Graphics = Renderer->Stats(),
                                 .Backend = Renderer->Backend(),
                                 .Screen = Renderer->ScreenSize(),
                                 .PixelDensity = Renderer->PixelDensity(),
                                 .Camera = camera.Position,
                                 .CameraTarget = camera.Target,
                                 .CameraUp = camera.Up,
                                 .FieldOfView = camera.FieldOfView,
                                 .Near = camera.Near,
                                 .Far = camera.Far,
                                 .Models = &Models};
        DebugPointer pointer = ReadPointer();
        const bool isPasting = pointer.IsCommandDown && (pointer.TextKeys & BitOf(TextKey::Paste)) != 0;
        PastedText = isPasting ? Window->Clipboard() : std::string();
        pointer.Pasted = PastedText;
        IsPointerTaken = Editor->Draw(World, report, picture, pointer, *Renderer);
        IsKeyboardTaken = Editor->IsTyping();
        const EditorRequests requests = Editor->TakeRequests();
        if (!requests.Clipboard.empty())
        {
            Window->SetClipboard(requests.Clipboard);
        }

        if (requests.Volume)
        {
            Audio->SetVolume(*requests.Volume);
        }

        if (requests.IsStopping)
        {
            Game->OnStop(Context);
            World.ApplyDeferred();
        }

        IsQuitWanted = requests.IsQuitting;
    }

    u32 Application::ReadTextKeys() const
    {
        using platform::Button;
        constexpr std::array<std::pair<Button, TextKey>, 13> keys{{{Button::Left, TextKey::Left},
                                                                   {Button::Right, TextKey::Right},
                                                                   {Button::Home, TextKey::Home},
                                                                   {Button::End, TextKey::End},
                                                                   {Button::Delete, TextKey::Delete},
                                                                   {Button::Enter, TextKey::Enter},
                                                                   {Button::Escape, TextKey::Escape},
                                                                   {Button::Tab, TextKey::Tab},
                                                                   {Button::A, TextKey::SelectAll},
                                                                   {Button::C, TextKey::Copy},
                                                                   {Button::V, TextKey::Paste},
                                                                   {Button::X, TextKey::Cut},
                                                                   {Button::Z, TextKey::Undo}}};
        u32 down = 0;
        for (const auto& [button, key] : keys)
        {
            down |= Window->IsDown(button) ? BitOf(key) : 0U;
        }

        return down;
    }

    DebugPointer Application::ReadPointer() const
    {
        using platform::Button;
        const auto axis = [this](Button positive, Button negative)
        {
            return (Window->IsDown(positive) ? 1.0F : 0.0F) - (Window->IsDown(negative) ? 1.0F : 0.0F);
        };

        const auto either = [this](Button left, Button right)
        {
            return Window->IsDown(left) || Window->IsDown(right);
        };

        return {.At = Window->MousePosition(),
                .Wheel = Window->MouseWheel(),
                .IsDown = Window->IsDown(platform::Button::MouseLeft),
                .IsAvailable = Window->IsFocused() && !Input.IsCursorCaptured(),
                .Typed = Window->Typed(),
                .IsErasing = Window->IsDown(Button::Backspace),
                .IsCommandDown =
                    either(Button::LeftSuper, Button::RightSuper) || either(Button::LeftControl, Button::RightControl),
                .IsShiftDown = either(Button::LeftShift, Button::RightShift),
                .IsUndoDown = Window->IsDown(Button::Z),
                .IsPauseDown = Window->IsDown(Button::Period),
                .IsLookDown = Window->IsDown(Button::MouseRight),
                .Fly = {axis(Button::D, Button::A), axis(Button::E, Button::Q), axis(Button::W, Button::S)},
                .IsFrameDown = Window->IsDown(Button::F),
                .IsSaveDown = Window->IsDown(Button::S),
                .TextKeys = ReadTextKeys()};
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
