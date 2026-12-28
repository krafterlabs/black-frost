#pragma once

#include <base/types.h>

namespace bfrost::platform {

    enum class Key : u8 {
        A,
        B,
        C,
        D,
        E,
        F,
        G,
        H,
        I,
        J,
        K,
        L,
        M,
        N,
        O,
        P,
        Q,
        R,
        S,
        T,
        U,
        V,
        W,
        X,
        Y,
        Z,
        Left,
        Right,
        Up,
        Down,
        Space,
        Enter,
        Escape,
        Shift,
        Control
    };

    enum class PadButton : u8 {
        DpadLeft,
        DpadRight,
        DpadUp,
        DpadDown,
        South,
        East,
        West,
        North,
        Start
    };

    enum class PadAxis : u8 {
        LeftX,
        LeftY,
        RightX,
        RightY
    };

}  // namespace bfrost::platform
