#include <platform/childProcess.h>

#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <array>
#include <csignal>
#include <vector>

extern char** environ;

namespace bfrost::platform
{
    namespace
    {
        constexpr usize READ_PER_POLL = usize{64} * 1024;
        constexpr i32 SIGNAL_EXIT = 128;

        bool Spawn(std::span<const std::string> command, i32 output, pid_t& id)
        {
            std::vector<std::string> copies(command.begin(), command.end());
            std::vector<char*> arguments;
            arguments.reserve(copies.size() + 1);
            for (std::string& argument : copies)
            {
                arguments.push_back(argument.data());
            }

            arguments.push_back(nullptr);
            posix_spawn_file_actions_t files;
            posix_spawnattr_t attributes;
            posix_spawn_file_actions_init(&files);
            posix_spawnattr_init(&attributes);
            posix_spawn_file_actions_addopen(&files, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
            posix_spawn_file_actions_adddup2(&files, output, STDOUT_FILENO);
            posix_spawn_file_actions_adddup2(&files, output, STDERR_FILENO);
            posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETPGROUP);
            posix_spawnattr_setpgroup(&attributes, 0);
            const bool isStarted =
                posix_spawnp(&id, arguments.front(), &files, &attributes, arguments.data(), environ) == 0;
            posix_spawnattr_destroy(&attributes);
            posix_spawn_file_actions_destroy(&files);
            return isStarted;
        }
    }  // namespace

    ChildProcess::~ChildProcess()
    {
        Stop();
    }

    bool ChildProcess::Start(std::span<const std::string> command)
    {
        std::array<i32, 2> ends{};
        if (IsRunning() || command.empty() || pipe(ends.data()) != 0)
        {
            return false;
        }

        fcntl(ends[0], F_SETFD, FD_CLOEXEC);
        fcntl(ends[1], F_SETFD, FD_CLOEXEC);
        fcntl(ends[0], F_SETFL, O_NONBLOCK);
        pid_t id = 0;
        const bool isStarted = Spawn(command, ends[1], id);
        close(ends[1]);
        if (!isStarted)
        {
            close(ends[0]);
            return false;
        }

        Id = id;
        Output = ends[0];
        return true;
    }

    bool ChildProcess::IsRunning() const
    {
        return Id > 0;
    }

    void ChildProcess::Read(std::string& output) const
    {
        std::array<char, 4096> part{};
        usize total = 0;
        while (total < READ_PER_POLL)
        {
            const ssize_t count = read(Output, part.data(), part.size());
            if (count <= 0)
            {
                return;
            }

            output.append(part.data(), static_cast<usize>(count));
            total += static_cast<usize>(count);
        }
    }

    std::optional<i32> ChildProcess::Poll(std::string& output)
    {
        if (!IsRunning())
        {
            return std::nullopt;
        }

        i32 status = 0;
        const bool isDone = waitpid(Id, &status, WNOHANG) == Id;
        Read(output);
        if (!isDone)
        {
            return std::nullopt;
        }

        Close();
        return WIFEXITED(status) ? WEXITSTATUS(status) : SIGNAL_EXIT + WTERMSIG(status);
    }

    void ChildProcess::Stop()
    {
        if (!IsRunning())
        {
            return;
        }

        kill(-Id, SIGKILL);
        i32 status = 0;
        waitpid(Id, &status, 0);
        Close();
    }

    void ChildProcess::Detach()
    {
        Close();
    }

    void ChildProcess::Close()
    {
        if (Output >= 0)
        {
            close(Output);
        }

        Id = 0;
        Output = -1;
    }

}  // namespace bfrost::platform
