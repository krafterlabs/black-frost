#pragma once

#include <math/types/types.h>
#include <platform/input.h>

#include <memory>
#include <string>

namespace bfrost::platform
{

    struct WindowDesc
    {
    public:
        std::string Title = "Blackfrost";
        Extent2 Size{1280, 720};
        u32 FrameRate = 60;
        bool VSync = false;
    };

    class Window
    {
    public:
        Window() = default;
        virtual ~Window() = default;

        Window(Window&&) = delete;

        static std::unique_ptr<Window> Create(const WindowDesc& desc);

        virtual bool PumpEvents() = 0;

        virtual bool IsFocused() const = 0;
        virtual bool IsDown(Button button) const = 0;
        virtual Vec2 MouseDelta() const = 0;
        virtual void SetCursorCaptured(bool isCaptured) = 0;
        virtual u64 Microseconds() const = 0;
    };

}  // namespace bfrost::platform
