#pragma once

#include <world/world.h>

#include <string>
#include <string_view>
#include <vector>

namespace bfrost::application
{

    struct OutlineEntry
    {
    public:
        world::EntityId Entity;
        std::string Name;
    };

    struct OutlineRow
    {
    public:
        std::string Group;
        std::vector<OutlineEntry> Entries;
    };

    inline constexpr usize OUTLINE_GROUP_SIZE = 8;

    std::string NameOf(world::World& world, world::EntityId entity);
    std::vector<OutlineRow> OutlineOf(world::World& world, std::string_view search);

}  // namespace bfrost::application
