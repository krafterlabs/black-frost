#pragma once

#include "imgui/widgets.h"

#include <application/modelLibrary.h>

#include <world/world.h>

#include <array>

namespace bfrost::editor
{

    class Properties
    {
    public:
        void Show(const Look& look, world::World& world, world::EntityId entity,
                  const application::ModelLibrary* models);

    private:
        void ShowHead(const Look& look, world::World& world, world::EntityId entity);
        void ShowTransform(const Look& look, Transform& transform);

    private:
        std::array<char, 64> Typed{};
        Vec3 Degrees{0.0F};
        Quat Turned{1.0F, 0.0F, 0.0F, 0.0F};
    };

}  // namespace bfrost::editor
