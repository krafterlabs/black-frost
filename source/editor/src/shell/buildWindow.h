#pragma once

#include "command.h"
#include "imgui/widgets.h"
#include "job.h"

#include <string>

namespace bfrost::editor
{

    class BuildWindow
    {
    public:
        void Load(const std::filesystem::path& settingsFolder);
        void Open();
        bool HasProject() const;
        void Start(Action action, usize lines);
        void Stop();
        bool Show(const Look& look, usize lines, std::string& clipboard);

    private:
        void ShowActions(usize lines, std::string& clipboard);
        void ShowLog(const Look& look) const;

    private:
        Project Game;
        Job Running;
        i32 Kind = 0;
        bool IsOpen = false;
        bool IsWanted = false;
    };

}  // namespace bfrost::editor
