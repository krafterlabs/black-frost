#pragma once

#include <base/types.h>

#include <optional>
#include <span>
#include <string>

namespace bfrost::platform
{

    class ChildProcess
    {
    public:
        ChildProcess() = default;
        ~ChildProcess();

        ChildProcess(ChildProcess&&) = delete;

        bool Start(std::span<const std::string> command);
        bool IsRunning() const;
        std::optional<i32> Poll(std::string& output);
        void Stop();
        void Detach();

    private:
        void Read(std::string& output) const;
        void Close();

    private:
        i32 Id = 0;
        i32 Output = -1;
    };

}  // namespace bfrost::platform
