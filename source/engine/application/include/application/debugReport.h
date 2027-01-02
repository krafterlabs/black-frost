#pragma once

#include <application/modelLibrary.h>
#include <renderer/renderer.h>

#include <optional>
#include <string>
#include <string_view>

namespace bfrost::application
{

    struct DebugReport
    {
    public:
        f32 FrameSeconds = 0.0F;
        f32 BuildSeconds = 0.0F;
        u64 UptimeMicroseconds = 0;
        u64 PeakMemoryBytes = 0;
        u32 Entities = 0;
        renderer::FrameStats Graphics{};
        std::string_view Backend{};
        Vec2 Screen{0.0F, 0.0F};
        f32 PixelDensity = 1.0F;
        Vec3 Camera{0.0F};
        Vec3 CameraTarget{0.0F};
        Vec3 CameraUp{0.0F, 1.0F, 0.0F};
        f32 FieldOfView = 45.0F;
        f32 Near = 0.5F;
        f32 Far = 8000.0F;
        ModelLibrary* Models = nullptr;
    };

    enum class TextKey : u8
    {
        Left,
        Right,
        Home,
        End,
        Delete,
        Enter,
        Escape,
        Tab,
        SelectAll,
        Copy,
        Paste,
        Cut,
        Undo
    };

    constexpr u32 BitOf(TextKey key)
    {
        return 1U << static_cast<u32>(key);
    }

    struct DebugPointer
    {
    public:
        Vec2 At{0.0F, 0.0F};
        f32 Wheel = 0.0F;
        bool IsDown = false;
        bool IsAvailable = false;
        std::u32string_view Typed{};
        bool IsErasing = false;
        bool IsCommandDown = false;
        bool IsShiftDown = false;
        bool IsUndoDown = false;
        bool IsPauseDown = false;
        bool IsLookDown = false;
        Vec3 Fly{0.0F};
        bool IsFrameDown = false;
        bool IsSaveDown = false;
        u32 TextKeys = 0;
        std::string_view Pasted{};
    };

    struct EditorRequests
    {
    public:
        bool IsQuitting = false;
        std::string Clipboard{};
        std::optional<f32> Volume{};
        bool IsStopping = false;
    };

}  // namespace bfrost::application
