#pragma once

#include "imgui/theme.h"

#include <world/world.h>

namespace bfrost::editor
{

    struct EntityKind
    {
    public:
        const char* Icon = "";
        u32 Colour = 0;
    };

    EntityKind KindOf(const Look& look, world::World& world, world::EntityId entity);

}  // namespace bfrost::editor
