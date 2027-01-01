#pragma once

#include "imgui/widgets.h"
#include "textFile.h"

#include <filesystem>

namespace bfrost::editor
{

    class TextViewer
    {
    public:
        void Open(const std::filesystem::path& file);
        void Show(const Look& look, ImGuiID home);

    private:
        void ShowLines() const;

    private:
        std::filesystem::path File;
        TextFile Text;
        bool IsOpen = false;
        u32 FocusFrames = 0;
    };

}  // namespace bfrost::editor
