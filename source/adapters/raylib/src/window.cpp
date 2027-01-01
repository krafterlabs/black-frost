#include "pacing.h"
#include "raylibLog.h"

#include <platform/programFolder.h>
#include <platform/window.h>

#include <raylib.h>

#include <algorithm>
#include <string>
#include <vector>

namespace bfrost::raylib
{
    namespace
    {
        constexpr int MOUSE_BASE = static_cast<int>(platform::Button::MouseLeft);

        class RaylibWindow final : public platform::Window
        {
        public:
            ~RaylibWindow() override
            {
                CloseWindow();
            }

            bool PumpEvents() override
            {
                Tapped.clear();
                for (int key = GetKeyPressed(); key != 0; key = GetKeyPressed())
                {
                    Tapped.push_back(key);
                }

                Characters.clear();
                for (int character = GetCharPressed(); character != 0; character = GetCharPressed())
                {
                    Characters.push_back(static_cast<char32_t>(character));
                }

                return !IsCloseRequested();
            }

            bool IsFocused() const override
            {
                return IsWindowFocused();
            }

            bool IsDown(platform::Button button) const override
            {
                const int code = static_cast<int>(button);
                if (code >= MOUSE_BASE)
                {
                    return IsMouseButtonDown(code - MOUSE_BASE);
                }

                return code != 0 && (IsKeyDown(code) || std::ranges::find(Tapped, code) != Tapped.end());
            }

            Vec2 MouseDelta() const override
            {
                const ::Vector2 delta = GetMouseDelta();
                return {delta.x, delta.y};
            }

            Vec2 MousePosition() const override
            {
                const ::Vector2 at = GetMousePosition();
                return {at.x, at.y};
            }

            f32 MouseWheel() const override
            {
                return GetMouseWheelMove();
            }

            std::u32string_view Typed() const override
            {
                return Characters;
            }

            std::string Clipboard() const override
            {
                const char* text = GetClipboardText();
                return text != nullptr ? std::string(text) : std::string();
            }

            void SetClipboard(std::string_view text) override
            {
                SetClipboardText(std::string(text).c_str());
            }

            void SetCursorCaptured(bool isCaptured) override
            {
                if (isCaptured && !IsCursorHidden() && (!WasCaptured || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))
                {
                    DisableCursor();
                }
                else if (!isCaptured && WasCaptured)
                {
                    EnableCursor();
                }

                WasCaptured = isCaptured;
            }

            u64 Microseconds() const override
            {
                return static_cast<u64>(GetTime() * 1'000'000.0);
            }

        private:
            std::vector<int> Tapped;
            std::u32string Characters;
            bool WasCaptured = false;
        };
    }  // namespace

}  // namespace bfrost::raylib

namespace bfrost::platform
{

    std::filesystem::path ProgramFolder()
    {
        const std::filesystem::path folder(GetApplicationDirectory());
        return folder.has_filename() ? folder : folder.parent_path();
    }

    std::unique_ptr<Window> Window::Create(const WindowDesc& desc)
    {
        raylib::UseEngineLog();
        const unsigned int pacing = desc.VSync ? FLAG_VSYNC_HINT : 0U;
        const unsigned int smoothing = desc.AntiAliasing ? FLAG_MSAA_4X_HINT : 0U;
        SetConfigFlags(smoothing | raylib::SizingFlags(desc.HighDpi) | pacing);
        InitWindow(static_cast<int>(desc.Size.Width), static_cast<int>(desc.Size.Height), desc.Title.c_str());
        if (!IsWindowReady())
        {
            return nullptr;
        }

        SetWindowMinSize(static_cast<int>(desc.Size.Width / 2U), static_cast<int>(desc.Size.Height / 2U));
        SetExitKey(KEY_NULL);
        raylib::PaceFrames(desc.FrameRate);
        return std::make_unique<raylib::RaylibWindow>();
    }

}  // namespace bfrost::platform
