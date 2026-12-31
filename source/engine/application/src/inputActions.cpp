#include <application/inputActions.h>

#include <algorithm>
#include <utility>

namespace bfrost::application
{

    ActionId InputActions::AddAxis(std::vector<ButtonPair> pairs)
    {
        Actions.push_back({std::move(pairs), 0.0F, 0.0F});
        return {Actions.size() - 1};
    }

    ActionId InputActions::AddButton(std::initializer_list<platform::Button> buttons)
    {
        std::vector<ButtonPair> pairs;
        for (const platform::Button button : buttons)
        {
            pairs.push_back({platform::Button::None, button});
        }

        return AddAxis(std::move(pairs));
    }

    void InputActions::Read(platform::Window& window, bool isPointerTaken, bool isKeyboardTaken)
    {
        const auto isDown = [&](platform::Button button)
        {
            const bool isTaken = button < platform::Button::MouseLeft ? isKeyboardTaken : isPointerTaken;
            return !isTaken && window.IsDown(button);
        };

        HasFocus = window.IsFocused();

        const bool isNewCapture = IsCursorWanted && !IsCaptured;
        window.SetCursorCaptured(IsCursorWanted);
        IsCaptured = IsCursorWanted;
        Mouse = isNewCapture ? Vec2{0.0F, 0.0F} : window.MouseDelta();
        for (Action& action : Actions)
        {
            f32 value = 0.0F;
            for (const ButtonPair& pair : action.Pairs)
            {
                value += isDown(pair.Positive) ? 1.0F : 0.0F;
                value -= isDown(pair.Negative) ? 1.0F : 0.0F;
            }

            action.Previous = action.Value;
            action.Value = std::clamp(value, -1.0F, 1.0F);
        }
    }

    f32 InputActions::Axis(ActionId action) const
    {
        return action.Index < Actions.size() ? Actions[action.Index].Value : 0.0F;
    }

    bool InputActions::IsDown(ActionId action) const
    {
        return Axis(action) != 0.0F;
    }

    bool InputActions::WasPressed(ActionId action) const
    {
        return IsDown(action) && Actions[action.Index].Previous == 0.0F;
    }

}  // namespace bfrost::application
