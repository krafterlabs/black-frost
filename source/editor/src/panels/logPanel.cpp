#include "logPanel.h"

#include "imgui/icons.h"

#include <base/diagnostics/log.h>

#include <algorithm>
#include <format>
#include <utility>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 ROW = 24.0F;

        void Chip(const Look& look, const char* glyph, const char* name, u32 count, u32 colour, bool& isOn)
        {
            std::array<char, 48> text{};
            std::format_to_n(text.data(), text.size() - 1, "{}  {} {}", glyph, name, count);
            const f32 width = TextWidth(look, text.data(), look.Small) + 16.0F * look.Scale;
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const Box box{from, {from.x + width, from.y + ROW * look.Scale}};
            if (ImGui::InvisibleButton(name, {width, ROW * look.Scale}))
            {
                isOn = !isOn;
            }

            ImDrawList& list = *ImGui::GetWindowDrawList();
            if (isOn)
            {
                list.AddRectFilled(box.From, box.To, Paint(colour, 0.06F), 12.0F * look.Scale);
            }

            Edge(list, box, isOn ? colour : look.Colours.Edge, 12.0F * look.Scale);
            Write(look, list, {from.x + 8.0F * look.Scale, from.y + 6.0F * look.Scale},
                  isOn ? colour : look.Colours.Dim, text.data(), look.Small);
        }

        bool Trash(const Look& look)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const Box box{from, {from.x + ROW * look.Scale, from.y + ROW * look.Scale}};
            const bool isPressed = ImGui::InvisibleButton("clear", {ROW * look.Scale, ROW * look.Scale});
            ImDrawList& list = *ImGui::GetWindowDrawList();
            Fill(list, box, look.Colours.Header, 4.0F * look.Scale);
            Write(look, list, {from.x + 6.5F * look.Scale, from.y + 6.0F * look.Scale}, look.Colours.Text, icon::TRASH,
                  look.Small);
            Tooltip("Clear the console");
            return isPressed;
        }

        void Row(const Look& look, const LogLine& line, usize number)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const f32 width = ImGui::GetContentRegionAvail().x;
            const Box box{from, {from.x + width, from.y + look.Sizes.ConsoleRowHeight * look.Scale}};
            const bool isWarning = line.Level == Severity::Warning;
            const bool isError = line.Level == Severity::Error;
            const u32 mark = isError ? look.Colours.Error : isWarning ? look.Colours.Warning : look.Colours.Info;
            ImDrawList& list = *ImGui::GetWindowDrawList();
            if (isError || isWarning)
            {
                list.AddRectFilled(box.From, box.To, Paint(mark, 0.07F));
            }
            else if (number % 2 == 1)
            {
                list.AddRectFilled(box.From, box.To, Paint(look.Colours.Text, 0.025F));
            }

            const f32 top = Centred(look, from.y, look.Sizes.ConsoleRowHeight, look.Small);
            const f32 left = from.x + (look.Sizes.Padding + 1.0F) * look.Scale;
            const char* glyph = isError ? icon::FAILURE : isWarning ? icon::WARNING : icon::INFO;
            Write(look, list, {left + 0.0F * look.Scale, top}, mark, glyph, look.Small);
            Write(look, list, {left + 20.0F * look.Scale, top}, look.Colours.Dim, line.Time.c_str(), look.Small);
            Write(look, list, {left + 75.0F * look.Scale, top}, look.Colours.Soft, line.Source.c_str(), look.Small);
            Write(look, list, {left + 137.0F * look.Scale, top}, isError || isWarning ? mark : look.Colours.Text,
                  line.Message.c_str(), look.Small);
            ImGui::Dummy({width, look.Sizes.ConsoleRowHeight * look.Scale});
            if (ImGui::IsItemHovered() &&
                TextWidth(look, line.Message.c_str(), look.Small) > width - 146.0F * look.Scale)
            {
                ImGui::SetTooltip("%s", line.Message.c_str());
            }
        }
    }  // namespace

    void LogPanel::Show(const Look& look)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0.0F, 0.0F});
        const bool hasNewLines = Read();
        ShowBar(look);
        if (ImGui::BeginChild("lines"))
        {
            ShowLines(look, hasNewLines);
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();
    }

    bool LogPanel::Read()
    {
        const u64 written = Log::Instance().Written();
        if (std::exchange(Seen, written) == written)
        {
            return false;
        }

        const std::vector<std::string> kept = Log::Instance().Lines();
        const usize fresh = static_cast<usize>(std::min<u64>(kept.size(), written - Cleared));
        Lines.clear();
        for (usize at = kept.size() - fresh; at < kept.size(); ++at)
        {
            Lines.push_back(ParseLine(kept[at]));
        }

        return true;
    }

    void LogPanel::ShowBar(const Look& look)
    {
        const ImVec2 from = ImGui::GetCursorScreenPos();
        const f32 width = ImGui::GetContentRegionAvail().x;
        const LogCounts counts = CountOf(Lines);
        const f32 gap = 6.0F * look.Scale;
        ImGui::SetCursorScreenPos({from.x + look.Sizes.Padding * look.Scale, from.y + 5.0F * look.Scale});
        Chip(look, icon::INFO, "Info", counts.Info, look.Colours.Info, Filter.ShowsInfo);
        ImGui::SameLine(0.0F, gap);
        Chip(look, icon::WARNING, "Warnings", counts.Warnings, look.Colours.Warning, Filter.ShowsWarnings);
        ImGui::SameLine(0.0F, gap);
        Chip(look, icon::FAILURE, "Errors", counts.Errors, look.Colours.Error, Filter.ShowsErrors);
        ImGui::SameLine(0.0F, gap);
        const f32 room = from.x + width - 38.0F * look.Scale - ImGui::GetCursorScreenPos().x;
        SearchField(look, "Filter", Search, std::max(room, 60.0F * look.Scale), ROW * look.Scale);
        ImGui::SameLine(0.0F, gap);
        if (Trash(look))
        {
            Cleared = Seen;
            Lines.clear();
        }

        const f32 bottom = from.y + 34.0F * look.Scale;
        ImGui::GetWindowDrawList()->AddLine({from.x, bottom}, {from.x + width, bottom}, Paint(look.Colours.Line),
                                            look.Scale);
        ImGui::SetCursorScreenPos({from.x, bottom + 3.0F * look.Scale});
        ImGui::Dummy({0.0F, 0.0F});
    }

    void LogPanel::ShowLines(const Look& look, bool hasNewLines)
    {
        Filter.Search = Search.data();
        Shown.clear();
        for (usize at = 0; at < Lines.size(); ++at)
        {
            if (Passes(Lines[at], Filter))
            {
                Shown.push_back(at);
            }
        }

        const bool isAtEnd = ImGui::GetScrollY() >= ImGui::GetScrollMaxY();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(Shown.size()), look.Sizes.ConsoleRowHeight * look.Scale);
        while (clipper.Step())
        {
            for (int at = clipper.DisplayStart; at < clipper.DisplayEnd; ++at)
            {
                Row(look, Lines[Shown[static_cast<usize>(at)]], static_cast<usize>(at));
            }
        }

        if (hasNewLines && isAtEnd)
        {
            ImGui::SetScrollHereY(1.0F);
        }
    }

}  // namespace bfrost::editor
