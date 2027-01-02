#pragma once

#include <math/types/types.h>
#include <platform/input.h>

#include <memory>
#include <string>
#include <string_view>

namespace bfrost::platform
{

    struct WindowDesc
    {
    public:
        std::string Title = "Blackfrost";
        Extent2 Size{1280, 720};
        u32 FrameRate = 0;
        bool VSync = true;
        bool AntiAliasing = true;
        bool HighDpi = true;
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
        virtual Vec2 MousePosition() const = 0;
        virtual f32 MouseWheel() const = 0;

        virtual std::u32string_view Typed() const
        {
            return {};
        }

        virtual void SetClipboard(std::string_view) {}

        virtual std::string Clipboard() const
        {
            return {};
        }

        virtual void SetCursorCaptured(bool isCaptured) = 0;
        virtual u64 Microseconds() const = 0;
    };

}  // namespace bfrost::platform
