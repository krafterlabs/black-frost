#pragma once

#include "command.h"
#include "panels/hierarchy.h"

#include <application/commands.h>

#include <vector>

namespace bfrost::editor
{

    class SceneEdits
    {
    public:
        explicit SceneEdits(usize depth);

        void Change(Command command, world::World& world, Hierarchy& entities, const Vec3& at);
        void Apply(world::World& world, Hierarchy& entities);
        application::Commands& Queue() [[clang::lifetimebound]];
        bool IsMade(world::EntityId entity) const;

    private:
        void Keep(world::EntityId entity, Hierarchy& entities);

    private:
        application::Commands History;
        std::vector<world::EntityId> Made;
        Command Asked = Command::None;
    };

}  // namespace bfrost::editor
