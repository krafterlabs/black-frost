#pragma once

#include "imgui/widgets.h"

#include <application/commands.h>
#include <application/modelLibrary.h>

#include <world/world.h>

#include <array>

namespace bfrost::editor
{

    class Properties
    {
    public:
        void Show(const Look& look, world::World& world, world::EntityId entity,
                  const application::ModelLibrary* models, application::Commands& commands);

    private:
        void ShowHead(const Look& look, world::World& world, world::EntityId entity, application::Commands& commands);
        void ShowTransform(const Look& look, const Transform& transform, world::EntityId entity,
                           application::Commands& commands);
        void ShowModel(const Look& look, const world::Shape& shape, world::EntityId entity,
                       const application::ModelLibrary* models, application::Commands& commands);
        bool IsContinuing(u32 field);

    private:
        std::array<char, 64> Typed{};
        Vec3 Degrees{0.0F};
        Quat Turned{1.0F, 0.0F, 0.0F, 0.0F};
        u32 Dragged = 0;
    };

}  // namespace bfrost::editor
