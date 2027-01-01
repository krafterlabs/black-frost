#pragma once

#include <math/types/transform.h>

#include <world/world.h>

#include <map>
#include <utility>
#include <vector>

namespace bfrost::editor
{

    bool CanAdopt(world::World& world, world::EntityId child, world::EntityId parent);

    class Parenting
    {
    public:
        void Follow(world::World& world);

    private:
        struct Link
        {
        public:
            world::EntityId Child;
            world::EntityId Parent;
            Transform ParentSeen;
            Transform ChildSeen;
            Transform Local;
        };

        void Move(world::World& world, world::EntityId child, world::EntityId parent);

    private:
        std::map<u32, Link> Links;
        std::vector<std::pair<u32, world::EntityId>> Order;
    };

}  // namespace bfrost::editor
