#pragma once

#include "imgui/widgets.h"

namespace bfrost::editor
{

    enum class HelpPage : u8
    {
        None,
        Controls,
        About
    };

    void ShowHelpWindow(const Look& look, HelpPage& page);

}  // namespace bfrost::editor
