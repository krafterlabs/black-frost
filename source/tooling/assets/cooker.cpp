#include "tooling/assets/cooker.h"

#include "tooling/assets/readFile.h"

#include <base/diagnostics/logMacros.h>

#include <assets/assetPack.h>
#include <assets/packFormat.h>

#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace bfrost::tooling
{
    namespace
    {
        using Bytes = std::vector<unsigned char>;
        using Point = std::array<f32, 3>;
        using Tint = std::array<unsigned char, 4>;
        using Colours = std::map<std::string, Tint, std::less<>>;

        constexpr usize MOST_BYTES = std::numeric_limits<i32>::max();

        struct Mesh
        {
        public:
            std::vector<Point> Points;
            std::vector<Point> Corners;
            std::vector<Tint> Tints;
            Colours Materials;
            Tint Current{255, 255, 255, 255};
        };

        std::optional<Point> ReadPoint(std::istringstream& words)
        {
            Point point{};
            for (f32& value : point)
            {
                if (!(words >> value))
                {
                    return std::nullopt;
                }
            }

            return point;
        }

        std::optional<Colours> ReadColours(const std::filesystem::path& path)
        {
            const std::optional<std::string> text = ReadFile(path);
            if (!text)
            {
                return std::nullopt;
            }

            Colours colours;
            std::istringstream lines(*text);
            std::string name;
            for (std::string line; std::getline(lines, line);)
            {
                std::istringstream words(line);
                std::string word;
                words >> word;
                if (word == "newmtl")
                {
                    words >> name;
                }
                else if (word == "Kd")
                {
                    const std::optional<Point> colour = ReadPoint(words);
                    if (!colour || std::ranges::any_of(*colour, [](f32 part) { return part < 0.0F || part > 1.0F; }))
                    {
                        return std::nullopt;
                    }

                    colours[name] = {static_cast<unsigned char>((*colour)[0] * 255.0F),
                                     static_cast<unsigned char>((*colour)[1] * 255.0F),
                                     static_cast<unsigned char>((*colour)[2] * 255.0F), 255};
                }
            }

            return colours;
        }

        bool AddFace(Mesh& mesh, std::istringstream& words)
        {
            std::vector<Point> face;
            for (std::string word; words >> word;)
            {
                usize index = 0;
                const char* end = word.data() + std::min(word.find('/'), word.size());
                const auto [stop, error] = std::from_chars(word.data(), end, index);
                if (error != std::errc{} || stop != end || index == 0 || index > mesh.Points.size())
                {
                    return false;
                }

                face.push_back(mesh.Points[index - 1]);
            }

            for (usize at = 1; at + 1 < face.size(); ++at)
            {
                mesh.Corners.insert(mesh.Corners.end(), {face[0], face[at], face[at + 1]});
                mesh.Tints.insert(mesh.Tints.end(), 3, mesh.Current);
            }

            return face.size() >= 3;
        }

        bool ReadLine(Mesh& mesh, const std::string& line, const std::filesystem::path& folder)
        {
            std::istringstream words(line);
            std::string word;
            std::string name;
            words >> word;
            if (word == "mtllib")
            {
                words >> name;
                if (std::filesystem::path(name).filename() != name)
                {
                    return false;
                }

                std::optional<Colours> colours = ReadColours(folder / name);
                mesh.Materials = colours ? std::move(*colours) : Colours{};
                return colours.has_value();
            }

            if (word == "usemtl")
            {
                words >> name;
                const auto found = mesh.Materials.find(name);
                mesh.Current = found == mesh.Materials.end() ? mesh.Current : found->second;
                return found != mesh.Materials.end();
            }

            if (word == "v")
            {
                const std::optional<Point> point = ReadPoint(words);
                mesh.Points.push_back(point.value_or(Point{}));
                return point.has_value();
            }

            return word != "f" || AddFace(mesh, words);
        }

        void Append(Bytes& bytes, u64 value, usize size)
        {
            for (usize part = 0; part < size; ++part)
            {
                bytes.push_back(static_cast<unsigned char>(value >> (part * 8)));
            }
        }

        std::optional<Bytes> WriteMesh(const assets::MeshData& mesh)
        {
            Bytes raw;
            Append(raw, mesh.Corners.size(), 4);
            for (const Vec3& corner : mesh.Corners)
            {
                for (const f32 value : {corner.x, corner.y, corner.z})
                {
                    Append(raw, std::bit_cast<u32>(value), 4);
                }
            }

            for (const Color& tint : mesh.Tints)
            {
                raw.insert(raw.end(), {tint.R, tint.G, tint.B, tint.A});
            }

            return raw;
        }

        std::optional<Bytes> CookModel(const std::filesystem::path& path, std::string_view bytes)
        {
            const std::optional<assets::MeshData> mesh = assets::ReadModel(Bytes(bytes.begin(), bytes.end()));
            if (!mesh)
            {
                BFROST_LOG_ERROR(Base, "mesh refused file={}", path.string());
                return std::nullopt;
            }

            return WriteMesh(*mesh);
        }

        std::optional<Bytes> CookObj(const std::filesystem::path& path, std::string_view text)
        {
            Mesh mesh;
            std::istringstream lines{std::string(text)};
            u32 number = 1;
            for (std::string line; std::getline(lines, line); ++number)
            {
                if (!ReadLine(mesh, line, path.parent_path()))
                {
                    BFROST_LOG_ERROR(Base, "mesh refused file={} line={}", path.string(), number);
                    return std::nullopt;
                }
            }

            if (mesh.Corners.empty() || mesh.Corners.size() > MOST_BYTES / assets::MESH_CORNER_SIZE)
            {
                BFROST_LOG_ERROR(Base, "mesh refused file={} corners={}", path.string(), mesh.Corners.size());
                return std::nullopt;
            }

            assets::MeshData data;
            for (const Point& corner : mesh.Corners)
            {
                data.Corners.emplace_back(corner[0], corner[1], corner[2]);
            }

            for (const Tint& tint : mesh.Tints)
            {
                data.Tints.push_back({tint[0], tint[1], tint[2], tint[3]});
            }

            return WriteMesh(data);
        }

        bool AddSource(std::map<std::string, Bytes>& entries, const std::filesystem::path& path,
                       const std::filesystem::path& sources)
        {
            const std::optional<std::string> text = ReadFile(path);
            if (!text || text->size() > MOST_BYTES)
            {
                BFROST_LOG_ERROR(Base, "source not read file={}", path.string());
                return false;
            }

            std::filesystem::path name = path.lexically_relative(sources);
            std::optional<Bytes> raw = Bytes(text->begin(), text->end());
            if (path.extension() == ".obj" || path.extension() == ".glb")
            {
                raw = path.extension() == ".glb" ? CookModel(path, *text) : CookObj(path, *text);
                name.replace_extension(".mesh");
            }

            if (!raw)
            {
                return false;
            }

            if (!entries.emplace(name.generic_string(), std::move(*raw)).second)
            {
                BFROST_LOG_ERROR(Base, "two sources have one name name={}", name.generic_string());
                return false;
            }

            return true;
        }

        std::optional<std::map<std::string, Bytes>> ReadSources(const std::filesystem::path& sources)
        {
            std::error_code error;
            std::map<std::string, Bytes> entries;
            if (std::filesystem::is_symlink(sources, error))
            {
                BFROST_LOG_ERROR(Base, "linked source refused file={}", sources.string());
                return std::nullopt;
            }

            std::filesystem::recursive_directory_iterator entry(sources, error);
            for (; !error && entry != std::filesystem::recursive_directory_iterator{}; entry.increment(error))
            {
                const std::filesystem::path& path = entry->path();
                if (entry->is_symlink(error))
                {
                    BFROST_LOG_ERROR(Base, "linked source refused file={}", path.string());
                    return std::nullopt;
                }

                const bool isHidden = path.filename().string().starts_with('.');
                if (IsPrivate(path))
                {
                    BFROST_LOG_ERROR(Base, "private source refused file={}", path.string());
                    return std::nullopt;
                }

                if (isHidden && entry->is_directory(error))
                {
                    entry.disable_recursion_pending();
                }

                const bool isSkipped = isHidden || path.extension() == ".mtl" || !entry->is_regular_file(error);
                if (!isSkipped && !AddSource(entries, path, sources))
                {
                    return std::nullopt;
                }
            }

            if (error)
            {
                BFROST_LOG_ERROR(Base, "sources not read folder={}", sources.string());
                return std::nullopt;
            }

            return entries;
        }

        std::optional<Bytes> BuildPack(const std::map<std::string, Bytes>& entries)
        {
            Bytes pack(assets::PACK_MAGIC.begin(), assets::PACK_MAGIC.end());
            Append(pack, assets::PACK_VERSION, 4);
            Append(pack, entries.size(), 4);
            usize offset = assets::PACK_HEADER_SIZE + assets::PACK_ENTRY_SIZE * entries.size();
            Bytes blobs;
            for (const auto& [name, raw] : entries)
            {
                const u64 hash = assets::HashName(name);
                Bytes blob = assets::Deflate(raw);
                assets::Scramble(blob, hash);
                if ((blob.empty() && !raw.empty()) || offset + blob.size() > std::numeric_limits<u32>::max())
                {
                    BFROST_LOG_ERROR(Base, "pack refused at name={} size={}", name, raw.size());
                    return std::nullopt;
                }

                Append(pack, hash, 8);
                Append(pack, offset, 4);
                Append(pack, blob.size(), 4);
                Append(pack, raw.size(), 4);
                Append(pack, assets::Checksum(raw), 4);
                blobs.insert(blobs.end(), blob.begin(), blob.end());
                offset += blob.size();
            }

            pack.insert(pack.end(), blobs.begin(), blobs.end());
            return pack;
        }
    }  // namespace

    bool CookPack(const std::filesystem::path& sources, const std::filesystem::path& output)
    {
        const std::optional<std::map<std::string, Bytes>> entries = ReadSources(sources);
        const std::optional<Bytes> pack = entries ? BuildPack(*entries) : std::nullopt;
        if (!pack)
        {
            return false;
        }

        std::ofstream file(output, std::ios::binary);
        std::copy(pack->begin(), pack->end(), std::ostreambuf_iterator<char>(file));
        file.close();
        if (!file)
        {
            BFROST_LOG_ERROR(Base, "pack not written file={}", output.string());
            return false;
        }

        return true;
    }

}  // namespace bfrost::tooling
