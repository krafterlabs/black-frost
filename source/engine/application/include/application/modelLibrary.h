#pragma once

#include <renderer/renderer.h>
#include <scene/world.h>

#include <assets/assetPack.h>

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

        scene::ModelId Find(std::string_view name);

    private:
        renderer::Renderer& Renderer;
        const assets::AssetPack& Pack;
        std::map<std::string, scene::ModelId, std::less<>> Found;
    };

}  // namespace bfrost::application
