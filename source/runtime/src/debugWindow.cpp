#include "debugWindow.h"

namespace bfrost::runtime
{

    std::unique_ptr<application::DebugWindow> MakeDebugWindow(const application::DebugStyle& style)
    {
        return application::DebugWindow::Create(style);
    }

}  // namespace bfrost::runtime
