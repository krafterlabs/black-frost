#pragma once

#include "flight/terrain.h"
#include "view/models.h"

namespace rimerun
{

    constexpr bfrost::u8 FALLS_MARK = 252;

    Model FallsModel(const Terrain& terrain);

}  // namespace rimerun
