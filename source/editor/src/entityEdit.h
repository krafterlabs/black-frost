#pragma once

#include "command.h"

#include <application/modelLibrary.h>
#include <math/types/types.h>

#include <world/world.h>

#include <string>

namespace bfrost::editor
{

    inline constexpr f32 VALUE_LIMIT = 1'000'000.0F;

    f32 Sane(f32 value, f32 usual);
    world::EntityId CreateEntity(world::World& world, const Vec3& at);
    world::EntityId DuplicateEntity(world::World& world, world::EntityId entity);
    std::string CopiedText(Command command, world::World& world, const application::ModelLibrary* models,
                           world::EntityId entity);

}  // namespace bfrost::editor
