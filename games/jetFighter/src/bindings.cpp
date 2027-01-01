#include "bindings.h"

namespace rimerun
{
    using bfrost::platform::Button;

    void Bindings::Bind(bfrost::application::InputActions& input)
    {
        Turn = input.AddAxis({{Button::A, Button::D}, {Button::Left, Button::Right}});
        Climb = input.AddAxis({{Button::S, Button::W}, {Button::Down, Button::Up}});
        Roll = input.AddAxis({{Button::Q, Button::E}});
        Boost = input.AddButton({Button::LeftShift, Button::RightShift});
        Brake = input.AddButton({Button::Space});
        Confirm = input.AddButton({Button::Enter, Button::KpEnter});
        Fire = input.AddButton({Button::MouseLeft, Button::J});
        Launch = input.AddButton({Button::MouseRight, Button::K});
        Flare = input.AddButton({Button::F});
        Mute = input.AddButton({Button::M});
        View = input.AddButton({Button::C});
        Restart = input.AddButton({Button::R});
        Pause = input.AddButton({Button::P, Button::Escape});
        GrabMouse = input.AddButton({Button::MouseLeft});
        Throttle = input.AddAxis({{Button::Z, Button::X}});
        BarrelRoll = input.AddButton({Button::V});
        Loop = input.AddButton({Button::G});
        Reverse = input.AddButton({Button::B});
        NextTarget = input.AddButton({Button::T});
    }

    Controls Bindings::Read(const bfrost::application::InputActions& input) const
    {
        const bool isMouseFlying = input.IsCursorCaptured();
        return {.Turn = input.Axis(Turn),
                .Climb = input.Axis(Climb),
                .Roll = input.Axis(Roll),
                .Aim = isMouseFlying ? input.MouseDelta() : bfrost::Vec2{0.0F, 0.0F},
                .IsBoosting = input.IsDown(Boost),
                .IsBraking = input.IsDown(Brake),
                .Throttle = input.Axis(Throttle),
                .IsRolling = input.WasPressed(BarrelRoll),
                .IsLooping = input.WasPressed(Loop),
                .IsReversing = input.WasPressed(Reverse)};
    }

}  // namespace rimerun
