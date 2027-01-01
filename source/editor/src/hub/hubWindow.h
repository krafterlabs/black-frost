#pragma once

#include "imgui/theme.h"

#include <application/editorWindow.h>

#include <filesystem>
#include <memory>

namespace bfrost::editor
{

    std::unique_ptr<application::EditorWindow> MakeHub(const EditorSettings& settings,
                                                       const std::filesystem::path& root);

}  // namespace bfrost::editor
