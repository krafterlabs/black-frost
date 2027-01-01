#pragma once

#include "command.h"
#include "imgui/widgets.h"
#include "job.h"
#include "problems.h"

#include <string>

namespace bfrost::editor
{

    class BuildWindow
    {
    public:
        void Load(const std::filesystem::path& settingsFolder);
        void Open();
        bool HasProject() const;
        bool IsBusy() const;
        const std::filesystem::path& ProjectFolder() const [[clang::lifetimebound]];
        void Start(Action action, usize lines);
        void Run(Command command, usize lines);
        void Stop();
        bool Show(const Look& look, usize lines, const CodeProgram& code, std::string& clipboard);
        void OpenProject(const CodeProgram& code);
        void OpenCode(const CodeProgram& code, const std::filesystem::path& file, u32 line);

    private:
        void ShowActions(usize lines, std::string& clipboard);
        void ShowProblems(const Look& look, const CodeProgram& code);
        void ShowLog(const Look& look) const;

    private:
        Project Game;
        Job Running;
        platform::ChildProcess Editor;
        std::string Notice;
        i32 Kind = 0;
        bool IsOpen = false;
        bool IsWanted = false;
    };

}  // namespace bfrost::editor
