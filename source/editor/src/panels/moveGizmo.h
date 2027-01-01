#pragma once

#include <application/commands.h>
#include <application/debugReport.h>

namespace bfrost::editor
{

    class MoveGizmo
    {
    public:
        bool Show(const application::DebugReport& report, world::World& world, world::EntityId entity,
                  application::Commands& commands);

    private:
        bool HasMoved = false;
    };

}  // namespace bfrost::editor
