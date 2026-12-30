#include "debugWindow.h"

namespace bfrost::runtime
{

    std::unique_ptr<application::DebugWindow> MakeDebugWindow(const application::DebugStyle&)
    {
        return nullptr;
    }

}  // namespace bfrost::runtime
