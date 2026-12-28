#pragma once

#include <platform/window.h>

#include <set>

struct FakeHost {
public:
    bool IsOpen = true;
    bfrost::u64 Microseconds = 0;
    std::set<bfrost::platform::Key> Keys;
    std::set<bfrost::platform::PadButton> Buttons;
    bfrost::f32 Stick = 0.0F;
};

class FakeWindow final : public bfrost::platform::Window {
public:
    explicit FakeWindow(FakeHost& host) : Host(host) {}

    [[nodiscard]] bool PumpEvents() override {
        return Host.IsOpen;
    }

    [[nodiscard]] bool IsKeyDown(bfrost::platform::Key key) const override {
        return Host.Keys.contains(key);
    }

    [[nodiscard]] bool IsPadButtonDown(bfrost::platform::PadButton button) const override {
        return Host.Buttons.contains(button);
    }

    [[nodiscard]] bfrost::f32 PadAxisValue(bfrost::platform::PadAxis /*axis*/) const override {
        return Host.Stick;
    }

    [[nodiscard]] bfrost::u64 Microseconds() const override {
        return Host.Microseconds;
    }

private:
    FakeHost& Host;
};
