#pragma once

#include <platform/input.h>
#include <platform/window.h>

#include <initializer_list>
#include <limits>
#include <vector>

namespace bfrost::application
{

    struct ButtonPair
    {
    public:
        platform::Button Negative = platform::Button::None;
        platform::Button Positive = platform::Button::None;
    };

    struct ActionId
    {
    public:
        usize Index = std::numeric_limits<usize>::max();
    };

    class InputActions
    {
    public:
        ActionId AddAxis(std::vector<ButtonPair> pairs);
        ActionId AddButton(std::initializer_list<platform::Button> buttons);
        void Read(platform::Window& window, bool isPointerTaken = false, bool isKeyboardTaken = false);
        f32 Axis(ActionId action) const;
        bool IsDown(ActionId action) const;
        bool WasPressed(ActionId action) const;

        Vec2 MouseDelta() const
        {
            return Mouse;
        }

        bool IsFocused() const
        {
            return HasFocus;
        }

        bool IsCursorCaptured() const
        {
            return IsCaptured;
        }

        void SetCursorCaptured(bool isCaptured)
        {
            IsCursorWanted = isCaptured;
        }

    private:
        struct Action
        {
        public:
            std::vector<ButtonPair> Pairs;
            f32 Value = 0.0F;
            f32 Previous = 0.0F;
        };

    private:
        std::vector<Action> Actions;
        Vec2 Mouse{0.0F, 0.0F};
        bool IsCursorWanted = false;
        bool IsCaptured = false;
        bool HasFocus = false;
    };

}  // namespace bfrost::application
