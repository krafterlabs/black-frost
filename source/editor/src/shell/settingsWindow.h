#pragma once

#include "command.h"
#include "imgui/widgets.h"
#include "settingsForm.h"

#include <filesystem>

namespace bfrost::editor
{

    class SettingsWindow
    {
    public:
        void Open(const std::filesystem::path& folder);
        Command Show(const Look& look);

    private:
        Command ShowEditorPage(const Look& look);
        bool ShowFields(const Look& look, Form& form) const;

    private:
        Form Engine;
        Form Editor;
        std::filesystem::path Folder;
        bool IsOpen = false;
        bool IsWanted = false;
    };

}  // namespace bfrost::editor
