#pragma once

#include "settings.h"

#include <filesystem>

namespace bfrost::editor
{

    EditorSettings LoadEditorSettings(const std::filesystem::path& folder);
    bool SaveLayout(const std::filesystem::path& folder, const LayoutSettings& layout);
    bool ForgetLayout(const std::filesystem::path& folder);

}  // namespace bfrost::editor
