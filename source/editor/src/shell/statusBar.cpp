#include "bars.h"
#include "imgui/icons.h"

#include <base/version.h>

#include <imgui_internal.h>

#include <string>

namespace bfrost::editor
{
    namespace
    {
        f32 Words(const Look& look, f32 left, f32 top, u32 colour, const char* text)
        {
            Write(look, *ImGui::GetWindowDrawList(), {left, top}, colour, text, look.Small);
            return left + TextWidth(look, text, look.Small);
        }

        void Shortcuts(const Look& look, f32 right, f32 top)
        {
            const std::string name{PLATFORM};
            const std::string platform = "Blackfrost · " + (name == "macos" ? std::string("macOS") : name);
            const f32 gap = 20.0F * look.Scale;
            right -= TextWidth(look, platform.c_str(), look.Small);
            Words(look, right, top, look.Colours.Soft, platform.c_str());

            struct Shortcut
            {
            public:
                const char* Key;
                const char* Text;
                bool IsBuilt;
            };

            for (const Shortcut shortcut : {Shortcut{"\u2318S", "save", true}, Shortcut{"\u2318Z", "undo", true},
                                            Shortcut{"\u2318.", "pause", true}})
            {
                const f32 words = TextWidth(look, shortcut.Text, look.Small);
                right -= gap + words;
                Words(look, right, top, shortcut.IsBuilt ? look.Colours.Soft : look.Colours.Off, shortcut.Text);
                right -= KeycapWidth(look, shortcut.Key) + 5.0F * look.Scale;
                Keycap(look, *ImGui::GetWindowDrawList(), {right, top - 2.0F * look.Scale}, shortcut.Key,
                       !shortcut.IsBuilt);
                const ImVec2 to{right + words + KeycapWidth(look, shortcut.Key) + 5.0F * look.Scale,
                                top + 14.0F * look.Scale};
                if (!shortcut.IsBuilt && ImGui::IsMouseHoveringRect({right, top - 2.0F * look.Scale}, to))
                {
                    ImGui::SetTooltip("not built yet");
                }
            }
        }
    }  // namespace

    void ShowStatusBar(const Look& look, const std::string& selected, bool isPaused, bool isStopped)
    {
        const f32 height = look.Sizes.StatusHeight * look.Scale;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0F, 0.0F});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0F);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, {1.0F, 1.0F});
        ImGui::PushStyleColor(ImGuiCol_WindowBg, Paint(look.Colours.Bar));
        if (ImGui::BeginViewportSideBar("##status", nullptr, ImGuiDir_Down, height, ImGuiWindowFlags_NoScrollbar))
        {
            const ImVec2 from = ImGui::GetWindowPos();
            const f32 width = ImGui::GetWindowWidth();
            ImGui::GetWindowDrawList()->AddLine(from, {from.x + width, from.y}, Paint(look.Colours.Line), look.Scale);
            const f32 top = Centred(look, from.y, look.Sizes.StatusHeight, look.Small);
            const f32 gap = 20.0F * look.Scale;
            f32 left = from.x + 10.0F * look.Scale;
            ImGui::GetWindowDrawList()->AddCircleFilled({left + 3.0F * look.Scale, top + 6.0F * look.Scale},
                                                        3.0F * look.Scale, Paint(look.Colours.Running));
            left = Words(look, left + 11.0F * look.Scale, top, look.Colours.Running,
                         isStopped  ? "Stopped"
                         : isPaused ? "Paused"
                                    : "Running") +
                   gap;
            if (!selected.empty())
            {
                left = Words(look, left, top, look.Colours.Soft, "Selected: ");
                left = Words(look, left, top, look.Colours.Text, selected.c_str()) + gap;
            }

            Words(look, left, top, look.Colours.Soft,
                  isStopped ? "Save keeps the entities you made; the game's own are not saved"
                            : "Stop discards edits made while playing");
            Shortcuts(look, from.x + width - 10.0F * look.Scale, top);
        }

        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(3);
    }

}  // namespace bfrost::editor
