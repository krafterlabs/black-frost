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
        Vec3 Camera{0.0F};
        Vec3 CameraTarget{0.0F};
        const ModelLibrary* Models = nullptr;
    };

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
    };

    struct EditorRequests
    {
    public:
        bool IsQuitting = false;
        std::string Clipboard{};
        std::optional<f32> Volume{};
    };

}  // namespace bfrost::application
