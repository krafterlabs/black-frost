#pragma once

#include <span>
#include <string>

namespace bfrost::tooling
{

    bool RunProgram(std::span<const std::string> arguments);

}  // namespace bfrost::tooling
