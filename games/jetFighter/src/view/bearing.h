#pragma once

#include "flight/flight.h"

#include <string_view>

namespace rimerun
{

    std::string_view Way(const Flight& jet, bfrost::Vec3 to);

}  // namespace rimerun
