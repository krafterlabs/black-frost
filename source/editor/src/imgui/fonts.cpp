#include "fonts.h"

#include <imgui.h>

#include <filesystem>
#include <system_error>

namespace bfrost::editor
{
    namespace
    {
        constexpr const char* FONT_FILE = "fonts/Roboto-Medium.ttf";
        constexpr const char* ICON_FILE = "fonts/fa-solid-900.ttf";
    }  // namespace

    void LoadFonts()
    {
        std::error_code unreadable;
        ImFontAtlas& fonts = *ImGui::GetIO().Fonts;
        if (!std::filesystem::exists(FONT_FILE, unreadable))
        {
            fonts.AddFontDefaultVector();
            return;
        }

        fonts.AddFontFromFileTTF(FONT_FILE);
        if (std::filesystem::exists(ICON_FILE, unreadable))
        {
            ImFontConfig merged;
            merged.MergeMode = true;
            fonts.AddFontFromFileTTF(ICON_FILE, 0.0F, &merged);
        }
    }

}  // namespace bfrost::editor
