#pragma once

#include "imgui/widgets.h"

#include <world/world.h>

namespace bfrost::editor
{

    void ShowProperties(const Look& look, world::World& world, world::EntityId entity);

}  // namespace bfrost::editor
