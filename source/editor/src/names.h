#pragma once

#include <math/types/types.h>

#include <world/world.h>

#include <string>
#include <string_view>

namespace bfrost::editor
{

    std::string MeshName(std::string_view asset, world::ModelId model);
    std::string TransformText(const Transform& transform);

}  // namespace bfrost::editor
