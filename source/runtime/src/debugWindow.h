#pragma once

#include <application/debugWindow.h>

#include <memory>

namespace bfrost::runtime
{

    std::unique_ptr<application::DebugWindow> MakeDebugWindow();

}  // namespace bfrost::runtime
