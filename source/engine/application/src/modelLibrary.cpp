#include <application/modelLibrary.h>
#include <base/diagnostics/logMacros.h>

namespace bfrost::application
{
    ModelLibrary::ModelLibrary(renderer::Renderer& renderer, const assets::AssetPack& pack, bool keepsCorners)
        : Renderer(renderer),
          Pack(pack),
          KeepsCorners(keepsCorners)
    {
    }

    world::ModelId ModelLibrary::Find(std::string_view name)
    {
        if (const auto known = Found.find(name); known != Found.end())
        {
            return known->second;
        }

        const assets::MeshData mesh = Pack.Mesh(std::string(name) + ".mesh");
        world::ModelId model;
        if (mesh.Corners.empty())
        {
            BFROST_LOG_WARN(Engine, "model not found name={}", name);
        }
        else
        {
            model = Add(mesh.Corners, mesh.Tints);
        }

        Found.emplace(name, model);
        return model;
    }

    std::string_view ModelLibrary::NameOf(world::ModelId model) const
    {
        for (const auto& [name, found] : Found)
        {
            if (model.Index != 0 && found.Index == model.Index)
            {
                return name;
            }
        }

        return {};
    }

    world::ModelId ModelLibrary::Add(std::span<const Vec3> corners, std::span<const Color> tints)
    {
        world::ModelId model;
        if (corners.empty() || corners.size() != tints.size())
        {
            BFROST_LOG_WARN(Engine, "shape not added corners={} tints={}", corners.size(), tints.size());
            return model;
        }

        model.Index = Renderer.AddMesh(corners, tints);
        if (KeepsCorners && model.Index != 0)
        {
            Corners[model.Index].assign(corners.begin(), corners.end());
        }

        return model;
    }

    std::span<const Vec3> ModelLibrary::CornersOf(world::ModelId model) const
    {
        const auto kept = Corners.find(model.Index);
        return kept == Corners.end() ? std::span<const Vec3>{} : std::span<const Vec3>{kept->second};
    }

}  // namespace bfrost::application
