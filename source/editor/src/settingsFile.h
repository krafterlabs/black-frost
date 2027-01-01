#pragma once

#include "settings.h"

#include <filesystem>
#include <string_view>

namespace bfrost::editor
{

    EditorSettings LoadEditorSettings(const std::filesystem::path& folder);
    bool SaveLayout(const std::filesystem::path& folder, const LayoutSettings& layout);
    bool ForgetLayout(const std::filesystem::path& folder);
    bool WriteSettingsFile(const std::filesystem::path& folder, const char* name, std::string_view text);

}  // namespace bfrost::editor
