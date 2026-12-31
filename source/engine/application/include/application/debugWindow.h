#pragma once

#include <renderer/renderer.h>

#include <memory>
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
    };

    enum class DebugTheme : u8
    {
        Dark,
        Light
    };

    struct DebugStyle
    {
    public:
        static constexpr f32 MIN_SCALE = 0.5F;
        static constexpr f32 MAX_SCALE = 4.0F;

        f32 Scale = 1.0F;
        DebugTheme Theme = DebugTheme::Dark;
    };

    class DebugWindow
    {
    public:
        DebugWindow() = default;
        virtual ~DebugWindow() = default;

        DebugWindow(DebugWindow&&) = delete;

        static std::unique_ptr<DebugWindow> Create(const DebugStyle& style = {});

        virtual bool Draw(const DebugReport& report, const DebugPointer& pointer, renderer::Renderer& renderer) = 0;
    };

}  // namespace bfrost::application
