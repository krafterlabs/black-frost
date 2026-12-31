#pragma once

#include "imgui/widgets.h"

#include <application/commands.h>
#include <world/world.h>

#include <array>

namespace bfrost::editor
{

    class Properties
    {
    public:
        void Show(const Look& look, world::World& world, world::EntityId entity, application::Commands& commands);

    private:
        void Head(const Look& look, world::World& world, world::EntityId entity, application::Commands& commands);
        void ShowTransform(const Look& look, const Transform& transform, world::EntityId entity,
                           application::Commands& commands);
        void ShowShape(const Look& look, const world::Shape& shape, world::EntityId entity,
                       application::Commands& commands);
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
