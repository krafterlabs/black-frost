#pragma once

#include <application/debugWindow.h>

#include <array>

namespace bfrost::imgui
{

    class DebugPanel
    {
    public:
        void Show(const application::DebugReport& report, f32 scale);

    private:
        static constexpr usize HISTORY = 240;

        void ShowPerformance(const application::DebugReport& report) const;

    private:
        std::array<f32, HISTORY> History{};
        usize Next = 0;
    };

}  // namespace bfrost::imgui
