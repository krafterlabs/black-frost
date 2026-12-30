#include <application/modelLibrary.h>
#include <base/diagnostics/logMacros.h>

namespace bfrost::application
{
    ModelLibrary::ModelLibrary(renderer::Renderer& renderer, const assets::AssetPack& pack)
        : Renderer(renderer),
          Pack(pack)
    {
    }

    scene::ModelId ModelLibrary::Find(std::string_view name)
    {
        if (const auto known = Found.find(name); known != Found.end())
        {
            return known->second;
        }

        const assets::MeshData mesh = Pack.Mesh(std::string(name) + ".mesh");
        scene::ModelId model;
        if (mesh.Corners.empty())
        {
            BFROST_LOG_WARN(Engine, "model not found name={}", name);
        }
        else
        {
            model.Index = Renderer.AddMesh(mesh.Corners, mesh.Tints);
        }

        Found.emplace(name, model);
        return model;
    }

}  // namespace bfrost::application
