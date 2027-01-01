#pragma once

#include "command.h"
#include "panels/hierarchy.h"
#include "parenting.h"
#include "sceneFile.h"

#include <application/commands.h>

#include <span>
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
        void Adopt(world::World& world, world::EntityId child, world::EntityId parent);
        std::vector<SceneEntity> Kept(world::World& world) const;
        void Replace(world::World& world, Hierarchy& entities, std::span<const SceneEntity> scene);

    private:
        void Keep(world::World& world, world::EntityId entity, Hierarchy& entities);

    private:
        application::Commands History;
        std::vector<world::EntityId> Made;
        Parenting Family;
        Command Asked = Command::None;
    };

}  // namespace bfrost::editor
