#include "../application/fakeRenderer.h"
#include "editorWindow.h"
#include "sceneFile.h"

#include <doctest/doctest.h>

#include <filesystem>
#include <format>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    using bfrost::Transform;
    using bfrost::usize;
    using bfrost::Vec3;
    using bfrost::application::DebugPointer;
    using bfrost::editor::Command;
    using bfrost::editor::ReadScene;
    using bfrost::editor::Scene;
    using bfrost::editor::SceneEntity;
    using bfrost::editor::SceneText;
    using bfrost::world::EntityId;
    using bfrost::world::Name;
    using bfrost::world::Shape;
    using bfrost::world::World;

    struct Project
    {
    public:
        explicit Project(const char* name) : Path(std::filesystem::temp_directory_path() / name)
        {
            std::filesystem::remove_all(Path);
            std::filesystem::create_directories(Path / "config");
            std::ofstream(Path / "game.json", std::ios::binary) << "{}";
            std::ofstream(Path / "config" / "editorProject.ini", std::ios::binary)
                << std::format("[project]\nfolder = {}\ntool = /sdk/bin/bfrostTool\n", Path.string());
        }

        std::filesystem::path File() const
        {
            return Path / "scenes" / "main.scene";
        }

        std::string Saved() const
        {
            std::ostringstream text;
            text << std::ifstream(File(), std::ios::binary).rdbuf();
            return text.str();
        }

        std::filesystem::path Path;
    };

    struct Editor
    {
    public:
        explicit Editor(const Project& project)
        {
            bfrost::editor::EditorSettings settings;
            settings.Folder = project.Path / "config";
            Window = bfrost::editor::MakeEditor(settings);
        }

        void Draw(const DebugPointer& pointer = {})
        {
            Window->Draw(Scene, Report, 1, pointer, Renderer);
        }

        void Run(Command command)
        {
            Window->Run(command);
            Draw();
        }

        std::vector<EntityId> Alive() const
        {
            std::vector<EntityId> alive;
            Scene.EachAlive([&](EntityId entity) { alive.push_back(entity); });
            return alive;
        }

        bfrost::application::DebugReport Report{
            .FrameSeconds = 0.016F, .Screen = {1280.0F, 720.0F}, .CameraTarget = {1.0F, 2.0F, 3.0F}};
        FakeScreen Screen;
        FakeRenderer Renderer{Screen};
        World Scene;
        std::unique_ptr<bfrost::editor::Editor> Window;
    };

    TEST_CASE("SceneTextKeepsEveryComponentAndLeavesTheMissingOnesOut")
    {
        const std::vector<SceneEntity> written{
            {.Place = Transform{.Position = {1.5F, -2.0F, 3.0F}, .Scale = {2.0F, 2.0F, 2.0F}},
             .Look = Shape{.Tint = {.R = 1, .G = 2, .B = 3, .A = 4}, .Model = {}, .IsHidden = true},
             .Label = Name{"Crate; big\nred"}},
            {}};

        const Scene read = ReadScene(SceneText(written, nullptr), nullptr);

        REQUIRE(read.Entities.size() == 2);
        const SceneEntity crate = read.Entities[0];
        CHECK(crate.Place.value_or(Transform{}).Position == Vec3{1.5F, -2.0F, 3.0F});
        CHECK(crate.Place.value_or(Transform{}).Scale == Vec3{2.0F, 2.0F, 2.0F});
        CHECK(crate.Look.value_or(Shape{}).Tint.B == 3);
        CHECK(crate.Look.value_or(Shape{}).IsHidden);
        CHECK(crate.Label.value_or(Name{}).Text == "Crate, big red");
        CHECK_FALSE(read.Entities[1].Place.has_value());
        CHECK_FALSE(read.Entities[1].Look.has_value());
        CHECK_FALSE(read.Entities[1].Label.has_value());
    }

    TEST_CASE("BrokenSceneTextIsRefusedWhole")
    {
        const std::string head = "[scene]\nversion = 1\nentities = 1\n[entity1]\nkind = entity\n";
        const std::string place = "position = 0 0 0\nrotation = 1 0 0 0\n";
        const std::vector<std::string> broken{"",
                                              "garbage",
                                              "[scene]\nversion = 2\nentities = 0\n",
                                              "[scene]\nversion = 1\nentities = -1\n",
                                              "[scene]\nversion = 1\nentities = 4000000000\n",
                                              "[scene]\nversion = 1\nentities = 2\n[entity1]\nkind = entity\n",
                                              head + place,
                                              head + place + "scale = 1 1\n",
                                              head + place + "scale = 1 1 nan\n",
                                              head + place + "scale = 1 1 1e30\n",
                                              head + place + "scale = 1 1 1 1\n",
                                              head + "position = 0 0 0\nrotation = 0 0 0 0\nscale = 1 1 1\n",
                                              head + "tint = 300 0 0 255\n",
                                              head + "tint = 0 0 0 255\nhidden = maybe\n",
                                              head + std::format("name = {}\n", std::string(150, 'a')),
                                              head + "name = one\nname = two\n"};

        for (const std::string& text : broken)
        {
            const Scene read = ReadScene(text, nullptr);

            CAPTURE(text);
            CHECK_FALSE(read.Problem.empty());
            CHECK(read.Entities.empty());
        }
    }

    TEST_CASE("SavedEntitiesComeBackInANewEditorAndTheGamesOwnAreNotSaved")
    {
        const Project project{"bfrost scene save"};
        Editor first{project};
        first.Scene.Add<Name>(first.Scene.Create(), {"Jet"});
        first.Draw();
        first.Run(Command::CreateEntity);

        first.Run(Command::SaveScene);
        Editor second{project};
        second.Draw();

        CHECK(project.Saved().find("New entity") != std::string::npos);
        CHECK(project.Saved().find("Jet") == std::string::npos);
        REQUIRE(second.Alive().size() == 1);
        CHECK(second.Scene.Find<Name>(second.Alive()[0])->Text == "New entity");
        CHECK(second.Scene.Find<Transform>(second.Alive()[0])->Position == Vec3{1.0F, 2.0F, 3.0F});
    }

    TEST_CASE("ALargeSceneIsSavedAndComesBack")
    {
        const Project project{"bfrost scene large"};
        Editor first{project};
        first.Draw();
        for (int made = 0; made < 2500; ++made)
        {
            first.Run(Command::CreateEntity);
        }

        first.Run(Command::SaveScene);
        Editor second{project};
        second.Draw();

        CHECK(project.Saved().size() > bfrost::usize{256} * 1024);
        CHECK(second.Alive().size() == 2500);
    }

    TEST_CASE("CommandAndSSavesOnce")
    {
        const Project project{"bfrost scene keys"};
        Editor editor{project};
        editor.Draw();
        editor.Run(Command::CreateEntity);

        editor.Draw({.IsAvailable = true, .IsCommandDown = true, .IsSaveDown = true});
        editor.Draw();

        CHECK(project.Saved().find("entities = 1") != std::string::npos);
    }

    TEST_CASE("OpenSceneReplacesWhatWasMadeAndABrokenFileChangesNothing")
    {
        const Project project{"bfrost scene open"};
        Editor editor{project};
        editor.Draw();
        editor.Run(Command::CreateEntity);
        editor.Run(Command::SaveScene);
        editor.Run(Command::CreateEntity);

        editor.Run(Command::OpenScene);
        const usize opened = editor.Alive().size();
        std::ofstream(project.File(), std::ios::binary) << "[scene]\nversion = 9\n";
        editor.Run(Command::OpenScene);

        CHECK(opened == 1);
        CHECK(editor.Alive().size() == 1);
    }

    TEST_CASE("SaveLeavesAFileItCouldNotReadAsItWas")
    {
        const Project project{"bfrost scene unread"};
        std::filesystem::create_directories(project.Path / "scenes");
        std::ofstream(project.File(), std::ios::binary) << "half a scene";
        Editor editor{project};
        editor.Draw();

        editor.Run(Command::CreateEntity);
        editor.Run(Command::SaveScene);

        CHECK(project.Saved() == "half a scene");
    }

    TEST_CASE("StopBringsBackWhatPlayStartedWithAndAsksTheGameToStart")
    {
        const Project project{"bfrost scene stop"};
        Editor editor{project};
        const EntityId water = editor.Scene.Create();
        editor.Scene.Add<Transform>(water, {.Position = {5.0F, 0.0F, 0.0F}});
        editor.Draw();
        editor.Run(Command::Play);
        editor.Scene.Find<Transform>(water)->Position.x = 9.0F;
        editor.Run(Command::CreateEntity);

        editor.Run(Command::Stop);
        const bool isAsked = editor.Window->TakeRequests().IsStopping;
        const std::optional<bfrost::f32> first = editor.Window->UpdateSeconds(0.5F);
        const std::optional<bfrost::f32> later = editor.Window->UpdateSeconds(0.5F);

        CHECK(isAsked);
        CHECK(first.has_value());
        CHECK_FALSE(later.has_value());
        CHECK(editor.Alive() == std::vector<EntityId>{water});
        CHECK(editor.Scene.Find<Transform>(water)->Position.x == 5.0F);
    }

    TEST_CASE("StopKeepsWhatWasSavedWhileTheGameRan")
    {
        const Project project{"bfrost scene saved stop"};
        Editor editor{project};
        editor.Draw();
        editor.Run(Command::Play);
        editor.Run(Command::CreateEntity);
        editor.Run(Command::SaveScene);
        editor.Run(Command::CreateEntity);

        editor.Run(Command::Stop);

        CHECK(editor.Alive().size() == 1);
    }

    TEST_CASE("EditsMadeWhileStoppedAreKeptByTheNextStop")
    {
        const Project project{"bfrost scene kept"};
        Editor editor{project};
        editor.Draw();
        editor.Run(Command::Stop);
        editor.Run(Command::CreateEntity);

        editor.Run(Command::Play);
        editor.Run(Command::CreateEntity);
        editor.Run(Command::Stop);

        CHECK(editor.Alive().size() == 1);
    }

    TEST_CASE("UndoBringsBackADeletedEntityAndRemovesACreatedOne")
    {
        const Project project{"bfrost scene undo"};
        Editor editor{project};
        editor.Draw();
        editor.Run(Command::CreateEntity);

        editor.Run(Command::DeleteEntity);
        const usize deleted = editor.Alive().size();
        editor.Run(Command::Undo);
        const usize back = editor.Alive().size();
        editor.Run(Command::Undo);
        const usize unmade = editor.Alive().size();
        editor.Run(Command::Redo);
        editor.Run(Command::SaveScene);

        CHECK(deleted == 0);
        CHECK(back == 1);
        CHECK(unmade == 0);
        CHECK(project.Saved().find("entities = 1") != std::string::npos);
    }

    TEST_CASE("UndoOfADuplicateRemovesTheCopy")
    {
        const Project project{"bfrost scene copy"};
        Editor editor{project};
        editor.Draw();
        editor.Run(Command::CreateEntity);
        editor.Run(Command::DuplicateEntity);

        editor.Run(Command::Undo);

        CHECK(editor.Alive().size() == 1);
    }

    TEST_CASE("ASavedParentComesBackAndUnparentIsUndone")
    {
        const Project project{"bfrost scene parent"};
        std::filesystem::create_directories(project.Path / "scenes");
        std::ofstream(project.File(), std::ios::binary)
            << "[scene]\nversion = 1\nentities = 2\n[entity1]\nkind = entity\nname = Top\n"
               "[entity2]\nkind = entity\nname = Below\nparent = 1\n";
        Editor editor{project};
        editor.Draw();
        const std::vector<EntityId> alive = editor.Alive();
        REQUIRE(alive.size() == 2);

        editor.Run(Command::SelectPrevious);
        editor.Run(Command::Unparent);
        const EntityId loose = editor.Scene.Find<bfrost::world::Parent>(alive[1])->Of;
        editor.Run(Command::Undo);

        CHECK(loose == EntityId{});
        CHECK(editor.Scene.Find<bfrost::world::Parent>(alive[1])->Of == alive[0]);
    }
}  // namespace
