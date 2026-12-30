#pragma once

#include <renderer/renderer.h>

#include <assets/assetPack.h>
#include <world/world.h>

#include <map>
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

    private:
        renderer::Renderer& Renderer;
        const assets::AssetPack& Pack;
        std::map<std::string, world::ModelId, std::less<>> Found;
    };

}  // namespace bfrost::application
