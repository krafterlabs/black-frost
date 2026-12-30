#include "debugWindow.h"

namespace bfrost::runtime
{

    std::unique_ptr<application::DebugWindow> MakeDebugWindow()
    {
        return application::DebugWindow::Create();
    }

}  // namespace bfrost::runtime
