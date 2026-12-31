#pragma once

#include <application/commands.h>
#include <world/world.h>

#include <array>

namespace bfrost::editor
{

    class Properties
    {
    public:
        void Show(world::World& world, world::EntityId entity, application::Commands& commands, bool isRunning);

    private:
        void ShowName(world::World& world, world::EntityId entity, application::Commands& commands);
        void ShowTransform(const Transform& transform, world::EntityId entity, application::Commands& commands);
        void ShowShape(const world::Shape& shape, world::EntityId entity, application::Commands& commands);
        bool IsContinuing(u32 field);

    private:
        world::EntityId Shown;
        std::array<char, 64> Text{};
        Vec3 Angles{0.0F};
        u32 Dragged = 0;
        bool IsTurning = false;
        bool IsNaming = false;
    };

}  // namespace bfrost::editor
