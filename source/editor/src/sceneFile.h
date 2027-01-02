#pragma once

#include <application/modelLibrary.h>
#include <math/types/transform.h>

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace bfrost::editor
{

    struct SceneEntity
    {
    public:
        std::optional<Transform> Place{};
        std::optional<world::Shape> Look{};
        std::optional<world::Name> Label{};
        std::optional<usize> ParentAt{};
    };

    struct Scene
    {
    public:
        std::vector<SceneEntity> Entities{};
        std::string Problem{};
    };

    SceneEntity ReadEntity(world::World& world, world::EntityId entity);
    world::EntityId SpawnEntity(world::World& world, const SceneEntity& entity);
    std::string SceneText(std::span<const SceneEntity> entities, const application::ModelLibrary* models);
    Scene ReadScene(std::string_view text, application::ModelLibrary* models);

}  // namespace bfrost::editor
