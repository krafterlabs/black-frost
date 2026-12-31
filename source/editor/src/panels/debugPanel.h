#pragma once

#include <application/debugReport.h>

#include <array>

namespace bfrost::editor
{

    class DebugPanel
    {
    public:
        void Record(f32 frameSeconds);
        void Show(const application::DebugReport& report) const;

    private:
        static constexpr usize HISTORY = 240;

        void ShowPerformance(const application::DebugReport& report) const;

    private:
        std::array<f32, HISTORY> History{};
        usize Next = 0;
    };

}  // namespace bfrost::editor
