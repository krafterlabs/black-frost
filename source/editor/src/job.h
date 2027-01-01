#pragma once

#include <base/types.h>
#include <platform/childProcess.h>

#include <deque>
#include <filesystem>
#include <string>
#include <vector>

namespace bfrost::editor
{

    struct Project
    {
    public:
        std::filesystem::path Folder{};
        std::filesystem::path Tool{};
    };

    enum class Action : u8
    {
        Test,
        Package,
        Run
    };

    enum class JobState : u8
    {
        Idle,
        Running,
        Done,
        Failed
    };

    Project ReadProject(const std::filesystem::path& settingsFolder);
    std::vector<std::string> CommandFor(const Project& project, Action action, const char* kind);

    class Job
    {
    public:
        bool Start(const std::vector<std::string>& command, usize limit);
        void Update();
        void Stop();
        JobState State() const;
        const std::deque<std::string>& Lines() const [[clang::lifetimebound]];
        std::string Text() const;

    private:
        void Add(std::string_view output);
        void Keep(std::string line);

    private:
        platform::ChildProcess Process;
        std::deque<std::string> Log;
        std::string Partial;
        usize Limit = 0;
        JobState Current = JobState::Idle;
    };

}  // namespace bfrost::editor
