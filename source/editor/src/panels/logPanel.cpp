#include "logPanel.h"

#include <base/diagnostics/log.h>

#include <imgui.h>

#include <string_view>
#include <utility>

namespace bfrost::editor
{
    namespace
    {
        ImVec4 ColourOf(std::string_view line)
        {
            if (line.find(": ERROR: ") != std::string_view::npos || line.find(": CRITICAL: ") != std::string_view::npos)
            {
                return {0.95F, 0.38F, 0.34F, 1.0F};
            }

            if (line.find(": WARN: ") != std::string_view::npos)
            {
                return {0.93F, 0.74F, 0.30F, 1.0F};
            }

            return ImGui::GetStyleColorVec4(line.find(": TRACE: ") != std::string_view::npos ? ImGuiCol_TextDisabled
                                                                                             : ImGuiCol_Text);
        }
    }  // namespace

    void LogPanel::Show()
    {
        const u64 written = Log::Instance().Written();
        const bool hasNewLines = std::exchange(Read, written) != written;
        if (hasNewLines)
        {
            Lines = Log::Instance().Lines();
        }

        const bool isAtEnd = ImGui::GetScrollY() >= ImGui::GetScrollMaxY();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(Lines.size()));
        while (clipper.Step())
        {
            for (int at = clipper.DisplayStart; at < clipper.DisplayEnd; ++at)
            {
                const std::string& line = Lines[static_cast<usize>(at)];
                ImGui::PushStyleColor(ImGuiCol_Text, ColourOf(line));
                ImGui::TextUnformatted(line.data(), line.data() + line.size());
                ImGui::PopStyleColor();
            }
        }

        if (hasNewLines && isAtEnd)
        {
            ImGui::SetScrollHereY(1.0F);
        }
    }

}  // namespace bfrost::editor
