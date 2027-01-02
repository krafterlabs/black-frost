#pragma once

#include "command.h"
#include "panels/hierarchy.h"
#include "sceneEdits.h"
#include "sceneFile.h"

#include <application/editorWindow.h>

#include <filesystem>
#include <utility>
#include <vector>

namespace bfrost::editor
{

    struct SceneAccess
    {
    public:
        world::World& World;
        application::ModelLibrary* Models;
        SceneEdits& Edits;
        Hierarchy& Entities;
        const std::filesystem::path& Project;
        application::EditorRequests& Requests;
        usize Limit;
    };

    class SceneDocument
    {
    public:
        void Run(Command command, const SceneAccess& scene);
        void Follow(bool isStopped, const SceneAccess& scene);

    private:
        void Save(const SceneAccess& scene);
        void Open(const SceneAccess& scene);
        void Mark(const SceneAccess& scene);
        void Stop(const SceneAccess& scene);

    private:
        std::vector<SceneEntity> Made;
        std::vector<std::pair<world::EntityId, SceneEntity>> Others;
        bool IsFollowing = false;
        bool WasStopped = false;
        bool IsUnread = false;
    };

}  // namespace bfrost::editor
