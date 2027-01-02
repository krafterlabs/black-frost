#include "sceneDocument.h"

#include "settingsFile.h"
#include "textFile.h"

#include <base/diagnostics/logMacros.h>

#include <system_error>

namespace bfrost::editor
{
    namespace
    {
        constexpr const char* FOLDER = "scenes";
        constexpr const char* FILE_NAME = "main.scene";

        void Restore(world::World& world, world::EntityId entity, const SceneEntity& held)
        {
            if (!world.IsAlive(entity))
            {
                return;
            }

            if (held.Place)
            {
                world.Add<Transform>(entity, Transform{*held.Place});
            }

            if (held.Look)
            {
                world.Add<world::Shape>(entity, world::Shape{*held.Look});
            }

            if (held.Label)
            {
                world.Add<world::Name>(entity, world::Name{*held.Label});
            }
        }
    }  // namespace

    void SceneDocument::Run(Command command, const SceneAccess& scene)
    {
        if (command == Command::SaveScene)
        {
            Save(scene);
        }
        else if (command == Command::OpenScene)
        {
            Open(scene);
        }
        else if (command == Command::Stop && !WasStopped)
        {
            Stop(scene);
        }
    }

    void SceneDocument::Follow(bool isStopped, const SceneAccess& scene)
    {
        if (!IsFollowing)
        {
            std::error_code unreadable;
            if (!scene.Project.empty() && std::filesystem::exists(scene.Project / FOLDER / FILE_NAME, unreadable))
            {
                Open(scene);
            }

            Mark(scene);
            IsFollowing = true;
        }
        else if (WasStopped && !isStopped)
        {
            Mark(scene);
        }

        WasStopped = isStopped;
    }

    void SceneDocument::Save(const SceneAccess& scene)
    {
        if (scene.Project.empty())
        {
            BFROST_LOG_WARN(Engine, "scene not saved: the editor has no project");
            return;
        }

        if (IsUnread)
        {
            BFROST_LOG_WARN(Engine,
                            "scene not saved: fix or move the file that could not be read file=scenes/main.scene");
            return;
        }

        const std::vector<SceneEntity> kept = scene.Edits.Kept(scene.World);
        for (const SceneEntity& entity : kept)
        {
            if (entity.Look && entity.Look->Model.Index != 0 &&
                (scene.Models == nullptr || scene.Models->NameOf(entity.Look->Model).empty()))
            {
                BFROST_LOG_WARN(Engine, "a mesh made by the game is saved as a box name={}",
                                entity.Label ? entity.Label->Text : std::string());
            }
        }

        const std::string text = SceneText(kept, scene.Models);
        if (text.size() > scene.Limit)
        {
            BFROST_LOG_WARN(Engine, "scene not saved: it is larger than a scene file may be bytes={}", text.size());
            return;
        }

        if (WriteSettingsFile(scene.Project / FOLDER, FILE_NAME, text))
        {
            Made = kept;
            BFROST_LOG_INFO(Engine, "scene saved entities={} file=scenes/main.scene", kept.size());
        }
    }

    void SceneDocument::Open(const SceneAccess& scene)
    {
        if (scene.Project.empty())
        {
            return;
        }

        const TextFile file = ReadTextFile(scene.Project / FOLDER / FILE_NAME, scene.Limit);
        std::string text;
        for (const std::string& line : file.Lines)
        {
            text += line + '\n';
        }

        const Scene read = file.Problem.empty() && !file.IsCut
                               ? ReadScene(text, scene.Models)
                               : Scene{.Problem = file.IsCut ? "the file is too large" : file.Problem};
        std::error_code unreadable;
        IsUnread = !read.Problem.empty() && std::filesystem::exists(scene.Project / FOLDER / FILE_NAME, unreadable);
        if (!read.Problem.empty())
        {
            BFROST_LOG_WARN(Engine, "scene not opened: {} file=scenes/main.scene", read.Problem);
            return;
        }

        scene.Edits.Replace(scene.World, scene.Entities, read.Entities);
        Made = read.Entities;
        BFROST_LOG_INFO(Engine, "scene opened entities={} file=scenes/main.scene", read.Entities.size());
    }

    void SceneDocument::Mark(const SceneAccess& scene)
    {
        Made = scene.Edits.Kept(scene.World);
        Others.clear();
        scene.World.EachAlive(
            [&](world::EntityId entity)
            {
                if (!scene.Edits.IsMade(entity))
                {
                    Others.emplace_back(entity, ReadEntity(scene.World, entity));
                }
            });
    }

    void SceneDocument::Stop(const SceneAccess& scene)
    {
        for (const auto& [entity, held] : Others)
        {
            Restore(scene.World, entity, held);
        }

        scene.Edits.Replace(scene.World, scene.Entities, Made);
        scene.Requests.IsStopping = true;
        BFROST_LOG_INFO(Engine, "play stopped entities={}", Made.size());
    }

}  // namespace bfrost::editor
