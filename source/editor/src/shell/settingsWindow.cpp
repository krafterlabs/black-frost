#include "settingsWindow.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <format>

namespace bfrost::editor
{
    namespace
    {
        void TextValue(std::string& value)
        {
            std::array<char, 256> text{};
            value.copy(text.data(), text.size() - 1);
            if (ImGui::InputText("##value", text.data(), text.size()))
            {
                value = text.data();
            }
        }

        void ChoiceValue(const Field& field, std::string& value)
        {
            if (!ImGui::BeginCombo("##value", value.c_str()))
            {
                return;
            }

            for (const char* choice : field.Choices)
            {
                if (ImGui::Selectable(choice, value == choice))
                {
                    value = choice;
                }
            }

            ImGui::EndCombo();
        }

        void FieldValue(const Field& field, std::string& value)
        {
            if (field.Kind == FieldKind::Toggle)
            {
                bool isOn = value == "true";
                if (ImGui::Checkbox("##value", &isOn))
                {
                    value = isOn ? "true" : "false";
                }
            }
            else if (field.Kind == FieldKind::Choice)
            {
                ChoiceValue(field, value);
            }
            else if (field.Kind == FieldKind::Text)
            {
                TextValue(value);
            }
            else
            {
                f32 number = std::strtof(value.c_str(), nullptr);
                const bool isWhole = field.Kind == FieldKind::Whole;
                const f32 step = isWhole ? 1.0F : (field.Highest - field.Lowest) * 0.002F;
                if (ImGui::DragFloat("##value", &number, step, field.Lowest, field.Highest, isWhole ? "%.0f" : "%g",
                                     ImGuiSliderFlags_AlwaysClamp))
                {
                    value = isWhole ? std::format("{}", static_cast<i32>(number)) : std::format("{}", number);
                }
            }
        }

        bool SaveAndRevert(const std::filesystem::path& folder, Form& form)
        {
            const bool isChanged = form.Values != form.Saved;
            ImGui::BeginDisabled(!isChanged);
            const bool isSaved = ImGui::Button("Save") && SaveForm(folder, form);
            ImGui::SameLine();
            if (ImGui::Button("Revert"))
            {
                form.Values = form.Saved;
            }

            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::TextDisabled("Only values that differ are written to config/%s beside this editor.",
                                OwnFileOf(form.Kind));
            return isSaved;
        }
    }  // namespace

    void SettingsWindow::Open(const std::filesystem::path& folder)
    {
        Folder = folder;
        Engine = LoadForm(folder, FormKind::Engine);
        Editor = LoadForm(folder, FormKind::Editor);
        IsOpen = true;
        IsWanted = true;
    }

    bool SettingsWindow::ShowFields(const Look& look, Form& form) const
    {
        const bool isSaved = SaveAndRevert(Folder, form);
        ImGui::Separator();
        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        if (!ImGui::BeginTable("fields", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit))
        {
            return isSaved;
        }

        ImGui::TableSetupColumn("Setting", ImGuiTableColumnFlags_WidthFixed, 200.0F * look.Scale);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthFixed, 220.0F * look.Scale);
        ImGui::TableSetupColumn("Project", ImGuiTableColumnFlags_WidthStretch);
        for (usize at = 0; at < form.Fields.size(); ++at)
        {
            const Field& field = form.Fields[at];
            ImGui::PushID(static_cast<int>(at));
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            const bool isOwn = form.Values[at] != form.Base[at];
            ImGui::TextUnformatted(field.Label);
            if (isOwn)
            {
                ImGui::SameLine();
                ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(Paint(look.Colours.Accent)), "*");
            }

            ImGui::TableNextColumn();
            ImGui::SetNextItemWidth(-1.0F);
            FieldValue(field, form.Values[at]);
            ImGui::TableNextColumn();
            if (isOwn)
            {
                ImGui::TextDisabled("project: %s", form.Base[at].c_str());
            }

            ImGui::PopID();
        }

        ImGui::EndTable();
        return isSaved;
    }

    Command SettingsWindow::ShowEditorPage(const Look& look)
    {
        Command chosen = Command::None;
        ImGui::TextUnformatted("Layout presets");
        ImGui::SameLine();
        chosen = ImGui::Button("Default") ? Command::ForgetLayout : chosen;
        ImGui::SameLine();
        chosen = ImGui::Button("Wide view") ? Command::WideLayout : chosen;
        ImGui::SameLine();
        ImGui::BeginDisabled();
        ImGui::Button("Code");
        ImGui::EndDisabled();
        NotBuiltTip();
        ImGui::SameLine();
        chosen = ImGui::Button("Save current") ? Command::SaveLayout : chosen;
        ImGui::Separator();
        return ShowFields(look, Editor) ? Command::ReloadSettings : chosen;
    }

    Command SettingsWindow::Show(const Look& look)
    {
        Command chosen = Command::None;
        if (!IsOpen)
        {
            return chosen;
        }

        const ImGuiViewport& screen = *ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(screen.WorkPos);
        ImGui::SetNextWindowSize(screen.WorkSize);
        if (IsWanted)
        {
            ImGui::SetNextWindowFocus();
            IsWanted = false;
        }

        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoCollapse |
                                           ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                                           ImGuiWindowFlags_NoSavedSettings;
        if (ImGui::Begin("Settings###settings", &IsOpen, flags) && ImGui::BeginTabBar("pages"))
        {
            if (ImGui::BeginTabItem("Project engine"))
            {
                ImGui::TextDisabled("engine.ini belongs to the game. Changes here apply at the next start.");
                ShowFields(look, Engine);
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Editor"))
            {
                chosen = ShowEditorPage(look);
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::End();
        return chosen;
    }

}  // namespace bfrost::editor
