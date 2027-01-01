#pragma once

#include "command.h"
#include "settings.h"

#include <application/editorWindow.h>

#include <memory>

namespace bfrost::editor
{

    class Editor : public application::EditorWindow
    {
    public:
        virtual world::EntityId Selected() const = 0;
        virtual void Run(Command command) = 0;
    };

    std::unique_ptr<Editor> MakeEditor(const EditorSettings& settings = {});

}  // namespace bfrost::editor
