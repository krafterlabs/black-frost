#include <platform/childProcess.h>

namespace bfrost::platform
{

    ChildProcess::~ChildProcess()
    {
        Stop();
    }

    bool ChildProcess::Start(std::span<const std::string>)
    {
        return false;
    }

    bool ChildProcess::IsRunning() const
    {
        return Id > 0 && Output >= 0;
    }

    void ChildProcess::Read(std::string&) const {}

    std::optional<i32> ChildProcess::Poll(std::string&)
    {
        return std::nullopt;
    }

    void ChildProcess::Stop() {}

    void ChildProcess::Detach() {}

    void ChildProcess::Close() {}

}  // namespace bfrost::platform
