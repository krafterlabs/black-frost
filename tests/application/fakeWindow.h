#pragma once

#include <platform/window.h>

#include <set>
#include <string>

struct FakeWindowState
{
    bool IsOpen = true;
    bool IsFocused = true;
    bfrost::u64 Microseconds = 0;
    std::set<bfrost::platform::Button> Down;
    bfrost::Vec2 Mouse{0.0F, 0.0F};
    bool IsMouseCaptured = false;
    bfrost::Vec2 Pointer{0.0F, 0.0F};
    bfrost::f32 Wheel = 0.0F;
    std::u32string Typed;
    std::string Clipboard;
};

class FakeWindow final : public bfrost::platform::Window
{
public:
    explicit FakeWindow(FakeWindowState& state) : WindowState(state) {}

    bool PumpEvents() override
    {
        return WindowState.IsOpen;
    }

    bool IsFocused() const override
    {
        return WindowState.IsFocused;
    }

    bool IsDown(bfrost::platform::Button button) const override
    {
        return WindowState.Down.contains(button);
    }

    bfrost::Vec2 MouseDelta() const override
    {
        return WindowState.Mouse;
    }

    bfrost::Vec2 MousePosition() const override
    {
        return WindowState.Pointer;
    }

    bfrost::f32 MouseWheel() const override
    {
        return WindowState.Wheel;
    }

    std::u32string_view Typed() const override
    {
        return WindowState.Typed;
    }

    std::string Clipboard() const override
    {
        return WindowState.Clipboard;
    }

    void SetClipboard(std::string_view text) override
    {
        WindowState.Clipboard = text;
    }

    void SetCursorCaptured(bool isCaptured) override
    {
        WindowState.IsMouseCaptured = isCaptured;
    }

    bfrost::u64 Microseconds() const override
    {
        return WindowState.Microseconds;
    }

private:
    FakeWindowState& WindowState;
};
