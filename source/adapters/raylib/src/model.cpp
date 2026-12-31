#include <base/diagnostics/logMacros.h>

#include <assets/assetPack.h>
#include <cgltf.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <memory>
#include <utility>

namespace bfrost::assets
{
    namespace
    {
        using File = std::unique_ptr<cgltf_data, decltype(&cgltf_free)>;

        constexpr usize MOST_CORNERS = std::numeric_limits<i32>::max() / 16;

        bool IsRead(const cgltf_data& data)
        {
            return data.file_type == cgltf_file_type_glb && data.bin != nullptr && data.buffers_count == 1 &&
                   data.buffers[0].uri == nullptr && data.buffers[0].size <= data.bin_size &&
                   data.extensions_required_count == 0 && data.images_count == 0 && data.animations_count == 0 &&
                   data.skins_count == 0;
        }

        std::span<const unsigned char> Element(const cgltf_data& data, const cgltf_accessor& accessor, usize at)
        {
            const cgltf_buffer_view* view = accessor.buffer_view;
            const usize size = cgltf_component_size(accessor.component_type) * cgltf_num_components(accessor.type);
            if (accessor.is_sparse != 0 || view == nullptr || view->has_meshopt_compression != 0 || size == 0 ||
                view->offset > data.buffers[0].size || view->size > data.buffers[0].size - view->offset ||
                accessor.offset > view->size || view->size - accessor.offset < size || at >= accessor.count)
            {
                return {};
            }

            const usize stride = view->stride != 0 ? view->stride : size;
            if (stride < size || accessor.count - 1 > (view->size - accessor.offset - size) / stride)
            {
                return {};
            }

            const std::span<const unsigned char> bin{static_cast<const unsigned char*>(data.bin), data.bin_size};
            return bin.subspan(view->offset + accessor.offset + at * stride, size);
        }

        std::optional<Vec3> Position(const cgltf_data& data, const cgltf_accessor& accessor, usize at)
        {
            if (accessor.component_type != cgltf_component_type_r_32f || accessor.type != cgltf_type_vec3)
            {
                return std::nullopt;
            }

            const std::span<const unsigned char> bytes = Element(data, accessor, at);
            std::array<f32, 3> point{};
            if (bytes.size() != sizeof(point))
            {
                return std::nullopt;
            }

            std::memcpy(point.data(), bytes.data(), sizeof(point));
            if (!std::ranges::all_of(point, [](f32 value) { return std::isfinite(value); }))
            {
                return std::nullopt;
            }

            return Vec3{point[0], point[1], point[2]};
        }

        std::optional<usize> Index(const cgltf_data& data, const cgltf_accessor* indices, usize at)
        {
            if (indices == nullptr)
            {
                return at;
            }

            const std::span<const unsigned char> bytes = Element(data, *indices, at);
            if (indices->type != cgltf_type_scalar || indices->component_type == cgltf_component_type_r_32f ||
                bytes.empty())
            {
                return std::nullopt;
            }

            usize index = 0;
            std::memcpy(&index, bytes.data(), bytes.size());
            return index;
        }

        f32 ToSrgb(f32 linear)
        {
            return linear <= 0.0031308F ? linear * 12.92F : 1.055F * std::pow(linear, 1.0F / 2.4F) - 0.055F;
        }

        std::optional<Color> Tint(const cgltf_material* material)
        {
            if (material == nullptr || material->has_pbr_metallic_roughness == 0)
            {
                return Color{255, 255, 255, 255};
            }

            const std::span<const f32, 4> factor{material->pbr_metallic_roughness.base_color_factor};
            if (!std::ranges::all_of(factor, [](f32 part) { return part >= 0.0F && part <= 1.0F; }))
            {
                return std::nullopt;
            }

            const auto byte = [](f32 part)
            {
                return static_cast<unsigned char>(ToSrgb(part) * 255.0F + 0.001F);
            };

            return Color{byte(factor[0]), byte(factor[1]), byte(factor[2]), 255};
        }

        bool AddPrimitive(MeshData& mesh, const cgltf_data& data, const cgltf_primitive& part, const glm::mat4& world)
        {
            const std::span<const cgltf_attribute> attributes{part.attributes, part.attributes_count};
            const cgltf_accessor* positions = nullptr;
            for (const cgltf_attribute& attribute : attributes)
            {
                if (attribute.type == cgltf_attribute_type_color)
                {
                    return false;
                }

                positions = attribute.type == cgltf_attribute_type_position ? attribute.data : positions;
            }

            const std::optional<Color> tint = Tint(part.material);
            if (part.type != cgltf_primitive_type_triangles || part.targets_count != 0 || positions == nullptr || !tint)
            {
                return false;
            }

            const usize count = part.indices != nullptr ? part.indices->count : positions->count;
            if (count % 3 != 0 || count > MOST_CORNERS - mesh.Corners.size())
            {
                return false;
            }

            const bool isMirrored = glm::determinant(glm::mat3(world)) < 0.0F;
            for (usize first = 0; first < count; first += 3)
            {
                std::array<Vec3, 3> corners{};
                for (usize corner = 0; corner < 3; ++corner)
                {
                    const std::optional<usize> index = Index(data, part.indices, first + corner);
                    const std::optional<Vec3> point =
                        index ? Position(data, *positions, *index) : std::optional<Vec3>{};
                    if (!point)
                    {
                        return false;
                    }

                    corners[corner] = Vec3(world * glm::vec4(*point, 1.0F));
                }

                if (isMirrored)
                {
                    std::swap(corners[1], corners[2]);
                }

                mesh.Corners.insert(mesh.Corners.end(), corners.begin(), corners.end());
                mesh.Tints.insert(mesh.Tints.end(), 3, *tint);
            }

            return true;
        }

        std::optional<MeshData> ReadScene(const cgltf_data& data)
        {
            const cgltf_scene* scene = data.scene != nullptr ? data.scene : data.scenes;
            if (scene == nullptr)
            {
                return std::nullopt;
            }

            std::vector<std::pair<const cgltf_node*, glm::mat4>> open;
            for (const cgltf_node* root : std::span{scene->nodes, scene->nodes_count})
            {
                open.emplace_back(root, glm::mat4(1.0F));
            }

            MeshData mesh;
            for (usize visited = 0; !open.empty(); ++visited)
            {
                const auto [node, parent] = open.back();
                open.pop_back();
                std::array<f32, 16> local{};
                cgltf_node_transform_local(node, local.data());
                const glm::mat4 world = parent * glm::make_mat4(local.data());
                for (const cgltf_node* child : std::span{node->children, node->children_count})
                {
                    open.emplace_back(child, world);
                }

                const usize count = node->mesh != nullptr ? node->mesh->primitives_count : 0;
                const bool isRead =
                    visited < data.nodes_count && node->has_mesh_gpu_instancing == 0 &&
                    std::ranges::all_of(
                        std::span{count != 0 ? node->mesh->primitives : nullptr, count},
                        [&](const cgltf_primitive& part) { return AddPrimitive(mesh, data, part, world); });
                if (!isRead)
                {
                    return std::nullopt;
                }
            }

            return mesh.Corners.empty() ? std::nullopt : std::optional{std::move(mesh)};
        }
    }  // namespace

    std::optional<MeshData> ReadModel(std::span<const unsigned char> glb)
    {
        const cgltf_options options{};
        cgltf_data* parsed = nullptr;
        if (cgltf_parse(&options, glb.data(), glb.size(), &parsed) != cgltf_result_success)
        {
            BFROST_LOG_ERROR(Base, "model refused: not a .glb file");
            return std::nullopt;
        }

        const File file{parsed, &cgltf_free};
        std::optional<MeshData> mesh = IsRead(*file) ? ReadScene(*file) : std::nullopt;
        if (!mesh)
        {
            BFROST_LOG_ERROR(Base, "model refused: only static triangle meshes with flat colours are read");
        }

        return mesh;
    }

}  // namespace bfrost::assets
