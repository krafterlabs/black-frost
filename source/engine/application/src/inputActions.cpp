#include <application/inputActions.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace bfrost::application {

    ActionId InputActions::AddAxis(AxisBinding binding) {
        Actions.push_back({std::move(binding), 0.0F});
        return {Actions.size() - 1};
    }

    void InputActions::Read(const platform::Window& window) {
        for (Action& action : Actions) {
            f32 value = 0.0F;
            for (const KeyPair& keys : action.Binding.Keys) {
                value += window.IsKeyDown(keys.Positive) ? 1.0F : 0.0F;
                value -= window.IsKeyDown(keys.Negative) ? 1.0F : 0.0F;
            }
            for (const ButtonPair& buttons : action.Binding.Buttons) {
                value += window.IsPadButtonDown(buttons.Positive) ? 1.0F : 0.0F;
                value -= window.IsPadButtonDown(buttons.Negative) ? 1.0F : 0.0F;
            }
            for (const platform::PadAxis stick : action.Binding.Sticks) {
                const f32 tilt = window.PadAxisValue(stick);
                value += std::abs(tilt) > DeadZone ? tilt : 0.0F;
            }
            action.Value = std::clamp(value, -1.0F, 1.0F);
        }
    }

    f32 InputActions::Axis(ActionId action) const {
        return action.Index < Actions.size() ? Actions[action.Index].Value : 0.0F;
    }

}  // namespace bfrost::application
