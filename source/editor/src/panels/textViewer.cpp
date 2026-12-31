#include "textViewer.h"

#include "imgui/icons.h"

#include <format>
#include <string>

namespace bfrost::editor
{

    void TextViewer::Open(const std::filesystem::path& file)
    {
        File = file;
        Text = ReadTextFile(file);
        IsOpen = true;
        FocusFrames = 2;
    }

    void TextViewer::Show(const Look& look, ImGuiID home)
    {
        if (!IsOpen)
        {
            return;
        }

        const std::string title = std::format("{}  {}###textViewer", icon::FILE, File.filename().string());
        ImGui::SetNextWindowDockID(home, ImGuiCond_Appearing);
        if (ImGui::Begin(title.c_str(), &IsOpen, ImGuiWindowFlags_NoSavedSettings))
        {
            const std::string path = File.generic_string();
            ImGui::TextDisabled("%s  |  read only%s", path.c_str(),
                                Text.IsCut ? "  |  only the first 256 KB are shown" : "");
            ImGui::PushStyleColor(ImGuiCol_Border, Paint(look.Colours.Line));
            if (ImGui::BeginChild("text", {0.0F, 0.0F}, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar))
            {
                ShowLines();
            }

            ImGui::EndChild();
            ImGui::PopStyleColor();
        }

        ImGui::End();
        if (FocusFrames > 0)
        {
            ImGui::SetWindowFocus(title.c_str());
            --FocusFrames;
        }
    }

    void TextViewer::ShowLines() const
    {
        if (!Text.Problem.empty())
        {
            ImGui::TextUnformatted(Text.Problem.c_str());
            return;
        }

        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(Text.Lines.size()));
        while (clipper.Step())
        {
            for (int at = clipper.DisplayStart; at < clipper.DisplayEnd; ++at)
            {
                const std::string& line = Text.Lines[static_cast<usize>(at)];
                ImGui::TextDisabled("%5d", at + 1);
                ImGui::SameLine();
                ImGui::TextUnformatted(line.data(), line.data() + line.size());
            }
        }
    }

}  // namespace bfrost::editor
