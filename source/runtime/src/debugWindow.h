#pragma once

#include <application/debugWindow.h>

#include <memory>

namespace bfrost::runtime
{

    std::unique_ptr<application::DebugWindow> MakeDebugWindow(const application::DebugStyle& style);

}  // namespace bfrost::runtime
