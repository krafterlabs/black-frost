#pragma once

#include "imgui/widgets.h"
#include "logLines.h"

#include <array>
#include <vector>

namespace bfrost::editor
{

    class LogPanel
    {
    public:
        void Show(const Look& look);

    private:
        bool Read();
        void ShowBar(const Look& look);
        void ShowLines(const Look& look, bool hasNewLines);

    private:
        std::vector<LogLine> Lines;
        std::vector<usize> Shown;
        std::array<char, 64> Search{};
        LogFilter Filter;
        u64 Seen = 0;
        u64 Cleared = 0;
    };

}  // namespace bfrost::editor
