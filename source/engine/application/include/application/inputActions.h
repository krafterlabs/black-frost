#pragma once

#include <platform/input.h>
#include <platform/window.h>

#include <vector>

namespace bfrost::application {

    struct KeyPair {
    public:
        platform::Key Negative = platform::Key::Left;
        platform::Key Positive = platform::Key::Right;
    };

    struct ButtonPair {
    public:
        platform::PadButton Negative = platform::PadButton::DpadLeft;
        platform::PadButton Positive = platform::PadButton::DpadRight;
    };

    struct AxisBinding {
    public:
        std::vector<KeyPair> Keys;
        std::vector<ButtonPair> Buttons;
        std::vector<platform::PadAxis> Sticks;
    };

    struct ActionId {
    public:
        usize Index = 0;
    };

    class InputActions {
    public:
        static constexpr f32 DEFAULT_DEAD_ZONE = 0.2F;

        explicit InputActions(f32 deadZone = DEFAULT_DEAD_ZONE) : DeadZone(deadZone) {}

        [[nodiscard]] ActionId AddAxis(AxisBinding binding);
        void Read(const platform::Window& window);
        [[nodiscard]] f32 Axis(ActionId action) const;

    private:
        struct Action {
        public:
            AxisBinding Binding;
            f32 Value = 0.0F;
        };

    private:
        std::vector<Action> Actions;
        f32 DeadZone;
    };

}  // namespace bfrost::application
