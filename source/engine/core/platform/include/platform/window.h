#pragma once

#include <math/types/types.h>
#include <platform/input.h>

#include <memory>
#include <string>

namespace bfrost::platform {

    struct WindowDesc {
    public:
        std::string Title = "Blackfrost";
        Extent2 Size{1280, 720};
        u32 FrameRate = 60;
        bool VSync = false;
    };

    class Window {
    public:
        [[nodiscard]] static std::unique_ptr<Window> Create(const WindowDesc& desc);

        Window() = default;
        virtual ~Window() = default;

        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
        Window(Window&&) = delete;
        Window& operator=(Window&&) = delete;

        [[nodiscard]] virtual bool PumpEvents() = 0;

        [[nodiscard]] virtual bool IsKeyDown(Key key) const = 0;
        [[nodiscard]] virtual bool IsPadButtonDown(PadButton button) const = 0;
        [[nodiscard]] virtual f32 PadAxisValue(PadAxis axis) const = 0;
        [[nodiscard]] virtual u64 Microseconds() const = 0;
    };

}  // namespace bfrost::platform
