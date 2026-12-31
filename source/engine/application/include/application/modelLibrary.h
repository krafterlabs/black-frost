#pragma once

#include <renderer/renderer.h>

#include <assets/assetPack.h>
#include <world/world.h>

#include <map>
#include <span>
#include <string>
#include <string_view>

namespace bfrost::application
{

    class ModelLibrary
    {
    public:
        ModelLibrary(renderer::Renderer& renderer [[clang::lifetimebound]],
                     const assets::AssetPack& pack [[clang::lifetimebound]]);

        world::ModelId Find(std::string_view name);
        std::string_view NameOf(world::ModelId model) const [[clang::lifetimebound]];
        world::ModelId Add(std::span<const Vec3> corners, std::span<const Color> tints);

    private:
        renderer::Renderer& Renderer;
        const assets::AssetPack& Pack;
        std::map<std::string, world::ModelId, std::less<>> Found;
    };

}  // namespace bfrost::application
