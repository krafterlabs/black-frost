#include "pacing.h"
#include "raylibLog.h"

#include <platform/window.h>

#include <raylib.h>

namespace bfrost::platform {
    namespace {
        constexpr int PAD = 0;

        int ToRaylib(Key key) {
            if (key <= Key::Z) {
                return KEY_A + static_cast<int>(key);
            }
            switch (key) {
            case Key::Left:
                return KEY_LEFT;
            case Key::Right:
                return KEY_RIGHT;
            case Key::Up:
                return KEY_UP;
            case Key::Down:
                return KEY_DOWN;
            case Key::Space:
                return KEY_SPACE;
            case Key::Enter:
                return KEY_ENTER;
            case Key::Escape:
                return KEY_ESCAPE;
            case Key::Shift:
                return KEY_LEFT_SHIFT;
            case Key::Control:
                return KEY_LEFT_CONTROL;
            default:
                return KEY_NULL;
            }
        }

        int ToRaylib(PadButton button) {
            switch (button) {
            case PadButton::DpadLeft:
                return GAMEPAD_BUTTON_LEFT_FACE_LEFT;
            case PadButton::DpadRight:
                return GAMEPAD_BUTTON_LEFT_FACE_RIGHT;
            case PadButton::DpadUp:
                return GAMEPAD_BUTTON_LEFT_FACE_UP;
            case PadButton::DpadDown:
                return GAMEPAD_BUTTON_LEFT_FACE_DOWN;
            case PadButton::South:
                return GAMEPAD_BUTTON_RIGHT_FACE_DOWN;
            case PadButton::East:
                return GAMEPAD_BUTTON_RIGHT_FACE_RIGHT;
            case PadButton::West:
                return GAMEPAD_BUTTON_RIGHT_FACE_LEFT;
            case PadButton::North:
                return GAMEPAD_BUTTON_RIGHT_FACE_UP;
            case PadButton::Start:
                return GAMEPAD_BUTTON_MIDDLE_RIGHT;
            }
            return GAMEPAD_BUTTON_UNKNOWN;
        }

        int ToRaylib(PadAxis axis) {
            switch (axis) {
            case PadAxis::LeftX:
                return GAMEPAD_AXIS_LEFT_X;
            case PadAxis::LeftY:
                return GAMEPAD_AXIS_LEFT_Y;
            case PadAxis::RightX:
                return GAMEPAD_AXIS_RIGHT_X;
            case PadAxis::RightY:
                return GAMEPAD_AXIS_RIGHT_Y;
            }
            return GAMEPAD_AXIS_LEFT_X;
        }

        class RaylibWindow final : public Window {
        public:
            RaylibWindow() = default;

            ~RaylibWindow() override {
                CloseWindow();
            }

            RaylibWindow(const RaylibWindow&) = delete;
            RaylibWindow& operator=(const RaylibWindow&) = delete;
            RaylibWindow(RaylibWindow&&) = delete;
            RaylibWindow& operator=(RaylibWindow&&) = delete;

            [[nodiscard]] bool PumpEvents() override {
                return !IsCloseRequested();
            }

            [[nodiscard]] bool IsKeyDown(Key key) const override {
                return ::IsKeyDown(ToRaylib(key));
            }

            [[nodiscard]] bool IsPadButtonDown(PadButton button) const override {
                return IsGamepadAvailable(PAD) && IsGamepadButtonDown(PAD, ToRaylib(button));
            }

            [[nodiscard]] f32 PadAxisValue(PadAxis axis) const override {
                if (!IsGamepadAvailable(PAD)) {
                    return 0.0F;
                }
                const f32 value = GetGamepadAxisMovement(PAD, ToRaylib(axis));
                const bool isVertical = axis == PadAxis::LeftY || axis == PadAxis::RightY;
                return isVertical ? -value : value;
            }

            [[nodiscard]] u64 Microseconds() const override {
                return static_cast<u64>(GetTime() * 1'000'000.0);
            }
        };
    }  // namespace

    std::unique_ptr<Window> Window::Create(const WindowDesc& desc) {
        UseEngineLog();
        if (desc.VSync) {
            SetConfigFlags(FLAG_VSYNC_HINT);
        }
        InitWindow(static_cast<int>(desc.Size.Width), static_cast<int>(desc.Size.Height), desc.Title.c_str());
        if (!IsWindowReady()) {
            return nullptr;
        }
        PaceFrames(desc.FrameRate);
        return std::make_unique<RaylibWindow>();
    }

}  // namespace bfrost::platform
