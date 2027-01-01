#include "job.h"

#include <base/config/config.h>

#include <algorithm>
#include <format>
#include <system_error>
#include <utility>

namespace bfrost::editor
{
    namespace
    {
        constexpr usize LINE_LIMIT = 2000;

        std::filesystem::path ProgramOfPackage(const std::filesystem::path& folder)
        {
            std::error_code unreadable;
            for (const std::filesystem::directory_entry& entry :
                 std::filesystem::directory_iterator(folder / "dist", unreadable))
            {
                if (entry.path().extension() == ".app")
                {
                    return entry.path() / "Contents" / "MacOS" / entry.path().stem();
                }
            }

            return {};
        }
    }  // namespace

    Project ReadProject(const std::filesystem::path& settingsFolder)
    {
        Config settings;
        std::error_code unreadable;
        const std::filesystem::path file = settingsFolder / "editorProject.ini";
        if (!std::filesystem::exists(file, unreadable) || !settings.Load(file.string()))
        {
            return {};
        }

        const Project project{.Folder = settings.Find("project", "folder").value_or(""),
                              .Tool = settings.Find("project", "tool").value_or("")};
        const bool isUsable = project.Folder.is_absolute() && project.Tool.is_absolute() &&
                              std::filesystem::exists(project.Folder / "game.json", unreadable);
        return isUsable ? project : Project{};
    }

    std::vector<std::string> CommandFor(const Project& project, Action action, const char* kind)
    {
        if (project.Folder.empty())
        {
            return {};
        }

        if (action == Action::Run)
        {
            const std::filesystem::path program = ProgramOfPackage(project.Folder);
            return program.empty() ? std::vector<std::string>{} : std::vector<std::string>{program.string()};
        }

        std::vector<std::string> command{project.Tool.string(), action == Action::Test ? "test" : "package",
                                         project.Folder.string()};
        if (action == Action::Test)
        {
            command.insert(command.end(), {"--config", kind});
        }

        return command;
    }

    bool Job::Start(const std::vector<std::string>& command, usize limit)
    {
        if (Current == JobState::Running || command.empty())
        {
            return false;
        }

        Limit = std::max<usize>(limit, 1);
        Log.clear();
        Partial.clear();
        std::string shown = "$";
        for (const std::string& argument : command)
        {
            shown += ' ';
            shown += argument;
        }

        Keep(std::move(shown));
        const bool isStarted = Process.Start(command);
        Current = isStarted ? JobState::Running : JobState::Failed;
        if (!isStarted)
        {
            Keep("The program could not be started.");
        }

        return isStarted;
    }

    void Job::Update()
    {
        if (Current != JobState::Running)
        {
            return;
        }

        std::string output;
        const std::optional<i32> code = Process.Poll(output);
        Add(output);
        if (!code)
        {
            return;
        }

        if (!Partial.empty())
        {
            Keep(std::exchange(Partial, {}));
        }

        Keep(std::format("Finished with exit code {}.", *code));
        Current = *code == 0 ? JobState::Done : JobState::Failed;
    }

    void Job::Stop()
    {
        if (Current != JobState::Running)
        {
            return;
        }

        Process.Stop();
        Keep("Stopped.");
        Current = JobState::Failed;
    }

    JobState Job::State() const
    {
        return Current;
    }

    const std::deque<std::string>& Job::Lines() const
    {
        return Log;
    }

    std::string Job::Text() const
    {
        std::string text;
        for (const std::string& line : Log)
        {
            text += line;
            text += '\n';
        }

        return text;
    }

    void Job::Add(std::string_view output)
    {
        for (const char letter : output)
        {
            const auto code = static_cast<unsigned char>(letter);
            if (letter == '\n')
            {
                Keep(std::exchange(Partial, {}));
            }
            else if (Partial.size() < LINE_LIMIT && letter != '\r')
            {
                Partial += code < 0x20U || code == 0x7FU ? ' ' : letter;
            }
        }
    }

    void Job::Keep(std::string line)
    {
        Log.push_back(std::move(line));
        while (Log.size() > Limit)
        {
            Log.pop_front();
        }
    }

}  // namespace bfrost::editor
