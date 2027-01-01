#include "sceneFile.h"

#include "entityEdit.h"

#include <base/config/config.h>

#include <glm/gtc/quaternion.hpp>

#include <charconv>
#include <cmath>
#include <cstdlib>
#include <format>

namespace bfrost::editor
{
    namespace
    {
        constexpr usize NAME_LENGTH = 100;
        constexpr std::string_view VERSION_READ = "1";

        std::string Written(std::string_view name)
        {
            std::string clean(name.substr(0, NAME_LENGTH));
            for (char& letter : clean)
            {
                const auto code = static_cast<unsigned char>(letter);
                letter = code < 0x20U || code == 0x7FU ? ' ' : letter == ';' ? ',' : letter;
            }

            return clean;
        }

        std::optional<std::vector<f32>> Numbers(const std::string& text, usize count)
        {
            std::vector<f32> numbers;
            const char* at = text.c_str();
            while (numbers.size() < count)
            {
                char* end = nullptr;
                const f32 number = std::strtof(at, &end);
                if (end == at || !std::isfinite(number) || std::abs(number) > VALUE_LIMIT)
                {
                    return std::nullopt;
                }

                numbers.push_back(number);
                at = end;
            }

            return *at == '\0' ? std::optional{numbers} : std::nullopt;
        }

        std::optional<usize> Count(const std::string& text)
        {
            usize count = 0;
            const char* end = text.data() + text.size();
            const auto [stop, failed] = std::from_chars(text.data(), end, count);
            return failed == std::errc{} && stop == end ? std::optional{count} : std::nullopt;
        }

        bool IsLooped(const std::vector<SceneEntity>& entities)
        {
            for (usize start = 0; start < entities.size(); ++start)
            {
                std::optional<usize> above = entities[start].ParentAt;
                for (usize step = 0; above; ++step)
                {
                    if (*above >= entities.size() || step >= entities.size())
                    {
                        return true;
                    }

                    above = entities[*above].ParentAt;
                }
            }

            return false;
        }

        bool ReadPlace(const Config& file, const std::string& section, SceneEntity& entity)
        {
            const std::optional<std::string> position = file.Find(section, "position");
            const std::optional<std::string> rotation = file.Find(section, "rotation");
            const std::optional<std::string> scale = file.Find(section, "scale");
            if (!position && !rotation && !scale)
            {
                return true;
            }

            const auto at = Numbers(position.value_or(""), 3);
            const auto turn = Numbers(rotation.value_or(""), 4);
            const auto size = Numbers(scale.value_or(""), 3);
            if (!at || !turn || !size)
            {
                return false;
            }

            const Quat facing{(*turn)[0], (*turn)[1], (*turn)[2], (*turn)[3]};
            const f32 length = glm::length(facing);
            if (length < 0.5F || length > 1.5F)
            {
                return false;
            }

            entity.Place = Transform{.Position = {(*at)[0], (*at)[1], (*at)[2]},
                                     .Rotation = glm::normalize(facing),
                                     .Scale = {(*size)[0], (*size)[1], (*size)[2]}};
            return true;
        }

        bool ReadLook(const Config& file, const std::string& section, SceneEntity& entity,
                      application::ModelLibrary* models)
        {
            const std::optional<std::string> tint = file.Find(section, "tint");
            if (!tint)
            {
                return true;
            }

            const auto colour = Numbers(*tint, 4);
            const std::string hidden = file.Find(section, "hidden").value_or("false");
            const std::string mesh = file.Find(section, "mesh").value_or("");
            if (!colour || (hidden != "true" && hidden != "false") || mesh.size() > NAME_LENGTH ||
                mesh.find('\n') != std::string::npos)
            {
                return false;
            }

            for (const f32 part : *colour)
            {
                if (part < 0.0F || part > 255.0F)
                {
                    return false;
                }
            }

            const auto channel = [&](usize at)
            {
                return static_cast<u8>((*colour)[at]);
            };

            world::Shape shape{.Tint = {.R = channel(0), .G = channel(1), .B = channel(2), .A = channel(3)},
                               .Model = {},
                               .IsHidden = hidden == "true"};
            if (!mesh.empty() && models != nullptr)
            {
                shape.Model = models->Find(mesh);
            }

            entity.Look = shape;
            return true;
        }

        std::optional<SceneEntity> ReadSection(const Config& file, const std::string& section,
                                               application::ModelLibrary* models)
        {
            if (file.Find(section, "kind") != "entity")
            {
                return std::nullopt;
            }

            SceneEntity entity;
            if (const std::optional<std::string> name = file.Find(section, "name"))
            {
                if (name->size() > NAME_LENGTH || name->find('\n') != std::string::npos)
                {
                    return std::nullopt;
                }

                entity.Label = world::Name{*name};
            }

            if (const std::optional<std::string> parent = file.Find(section, "parent"))
            {
                const std::optional<usize> number = Count(*parent);
                if (!number || *number == 0)
                {
                    return std::nullopt;
                }

                entity.ParentAt = *number - 1;
            }

            if (!ReadPlace(file, section, entity) || !ReadLook(file, section, entity, models))
            {
                return std::nullopt;
            }

            return entity;
        }
    }  // namespace

    SceneEntity ReadEntity(world::World& world, world::EntityId entity)
    {
        SceneEntity read;
        if (const Transform* transform = world.Find<Transform>(entity))
        {
            read.Place = *transform;
        }

        if (const world::Shape* shape = world.Find<world::Shape>(entity))
        {
            read.Look = *shape;
        }

        if (const world::Name* name = world.Find<world::Name>(entity))
        {
            read.Label = *name;
        }

        return read;
    }

    world::EntityId SpawnEntity(world::World& world, const SceneEntity& entity)
    {
        const world::EntityId spawned = world.Create();
        if (entity.Place)
        {
            world.Add<Transform>(spawned, Transform{*entity.Place});
        }

        if (entity.Look)
        {
            world.Add<world::Shape>(spawned, world::Shape{*entity.Look});
        }

        if (entity.Label)
        {
            world.Add<world::Name>(spawned, world::Name{*entity.Label});
        }

        return spawned;
    }

    std::string SceneText(std::span<const SceneEntity> entities, const application::ModelLibrary* models)
    {
        std::string text = std::format("[scene]\nversion = {}\nentities = {}\n", VERSION_READ, entities.size());
        usize at = 0;
        for (const SceneEntity& entity : entities)
        {
            text += std::format("\n[entity{}]\nkind = entity\n", ++at);
            if (entity.Label)
            {
                text += std::format("name = {}\n", Written(entity.Label->Text));
            }

            if (entity.ParentAt)
            {
                text += std::format("parent = {}\n", *entity.ParentAt + 1);
            }

            if (const std::optional<Transform>& place = entity.Place)
            {
                text +=
                    std::format("position = {} {} {}\nrotation = {} {} {} {}\nscale = {} {} {}\n", place->Position.x,
                                place->Position.y, place->Position.z, place->Rotation.w, place->Rotation.x,
                                place->Rotation.y, place->Rotation.z, place->Scale.x, place->Scale.y, place->Scale.z);
            }

            if (const std::optional<world::Shape>& look = entity.Look)
            {
                text += std::format("tint = {} {} {} {}\nhidden = {}\n", look->Tint.R, look->Tint.G, look->Tint.B,
                                    look->Tint.A, look->IsHidden);
                if (const std::string_view mesh = models != nullptr ? models->NameOf(look->Model) : std::string_view{};
                    !mesh.empty())
                {
                    text += std::format("mesh = {}\n", Written(mesh));
                }
            }
        }

        return text;
    }

    Scene ReadScene(std::string_view text, application::ModelLibrary* models)
    {
        Config file;
        if (!file.LoadText(text))
        {
            return {.Problem = "the file has a bad line"};
        }

        if (file.Find("scene", "version") != VERSION_READ)
        {
            return {.Problem = "the file is not a version 1 scene"};
        }

        const std::optional<usize> count = Count(file.Find("scene", "entities").value_or(""));
        if (!count || *count > text.size())
        {
            return {.Problem = "the entity count is not usable"};
        }

        Scene scene;
        for (usize at = 1; at <= *count; ++at)
        {
            std::optional<SceneEntity> entity = ReadSection(file, std::format("entity{}", at), models);
            if (!entity)
            {
                return {.Problem = std::format("entity {} is missing or has a bad value", at)};
            }

            scene.Entities.push_back(std::move(*entity));
        }

        if (IsLooped(scene.Entities))
        {
            return {.Problem = "a parent is missing or a loop"};
        }

        return scene;
    }

}  // namespace bfrost::editor
