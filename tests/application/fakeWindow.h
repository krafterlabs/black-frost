#pragma once

#include <platform/window.h>

#include <set>

struct FakeWindowState
{
    bool IsOpen = true;
    bool IsFocused = true;
    bfrost::u64 Microseconds = 0;
    std::set<bfrost::platform::Button> Down;
    bfrost::Vec2 Mouse{0.0F, 0.0F};
    bool IsMouseCaptured = false;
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
