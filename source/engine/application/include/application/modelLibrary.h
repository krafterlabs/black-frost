#pragma once

#include <renderer/renderer.h>

#include <assets/assetPack.h>
#include <world/world.h>

#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace bfrost::application
{

    class ModelLibrary
    {
    public:
        ModelLibrary(renderer::Renderer& renderer [[clang::lifetimebound]],
                     const assets::AssetPack& pack [[clang::lifetimebound]], bool keepsCorners = false);

        world::ModelId Find(std::string_view name);
        std::string_view NameOf(world::ModelId model) const [[clang::lifetimebound]];
        world::ModelId Add(std::span<const Vec3> corners, std::span<const Color> tints);
        std::span<const Vec3> CornersOf(world::ModelId model) const [[clang::lifetimebound]];

    private:
        renderer::Renderer& Renderer;
        const assets::AssetPack& Pack;
        std::map<std::string, world::ModelId, std::less<>> Found;
        std::map<u32, std::vector<Vec3>> Corners;
        bool KeepsCorners;
    };

}  // namespace bfrost::application
