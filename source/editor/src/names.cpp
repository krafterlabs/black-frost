#include "names.h"

#include <format>

namespace bfrost::editor
{

    std::string MeshName(std::string_view asset, world::ModelId model)
    {
        if (model.Index == 0)
        {
            return "Box";
        }

        return asset.empty() ? std::string("Generated mesh") : std::format("{}.mesh", asset);
    }

    std::string TransformText(const Transform& transform)
    {
        const auto three = [](const Vec3& value)
        {
            return std::format("{:.2f} {:.2f} {:.2f}", value.x + 0.0F, value.y + 0.0F, value.z + 0.0F);
        };

        return std::format("position {}, rotation {}, scale {}", three(transform.Position),
                           three(glm::degrees(glm::eulerAngles(transform.Rotation))), three(transform.Scale));
    }

}  // namespace bfrost::editor
