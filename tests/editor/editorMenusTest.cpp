#include "../application/fakeRenderer.h"
#include "editorWindow.h"
#include "names.h"
#include "settingsFile.h"
#include "textFile.h"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace
{
    using bfrost::application::DebugPointer;
    using bfrost::application::EditorRequests;
    using bfrost::editor::Command;
    using bfrost::editor::EditorSettings;
    using bfrost::editor::PanelId;
    using bfrost::world::EntityId;

    struct Folder
    {
    public:
        explicit Folder(const char* name) : Path(std::filesystem::temp_directory_path() / name)
        {
            std::filesystem::remove_all(Path);
            std::filesystem::create_directories(Path);
        }

        void Write(const char* file, std::string_view text) const
        {
            std::ofstream(Path / file, std::ios::binary) << text;
        }

        std::string Read(const char* file) const
        {
            std::stringstream text;
            text << std::ifstream(Path / file, std::ios::binary).rdbuf();
            return text.str();
        }

        std::filesystem::path Path;
    };

    struct Editor
    {
    public:
        explicit Editor(const EditorSettings& settings = {}) : Window(bfrost::editor::MakeEditor(settings)) {}

        void Draw(const DebugPointer& pointer = {})
        {
            Window->Draw(World, {.FrameSeconds = 0.016F, .Screen = {1280.0F, 720.0F}}, 1, pointer, Renderer);
        }

        EditorRequests Run(Command command)
        {
            Window->Run(command);
            Draw();
            return Window->TakeRequests();
        }

        bool Hover(bfrost::Vec2 at)
        {
            const DebugPointer pointer{.At = at, .IsAvailable = true};
            Draw(pointer);
            Draw(pointer);
            return Window->Draw(World, {.FrameSeconds = 0.016F, .Screen = {1280.0F, 720.0F}}, 1, pointer, Renderer);
        }

        void Click(bfrost::Vec2 at)
        {
            Hover(at);
            Draw({.At = at, .IsDown = true, .IsAvailable = true});
            Draw({.At = at, .IsAvailable = true});
            Draw({.At = at, .IsAvailable = true});
        }

        EntityId Named(const std::string& name)
        {
            const EntityId entity = World.Create();
            World.Add<bfrost::world::Name>(entity, {name});
            return entity;
        }

        FakeScreen Screen;
        FakeRenderer Renderer{Screen};
        bfrost::world::World World;
        std::unique_ptr<bfrost::editor::Editor> Window;
    };

    TEST_CASE("MenuSelectsTheNextAndPreviousEntityAndWrapsAround")
    {
        Editor editor;
        const EntityId jet = editor.Named("Jet");
        const EntityId gate = editor.Named("Gate");

        editor.Run(Command::SelectNext);
        const EntityId first = editor.Window->Selected();
        editor.Run(Command::SelectNext);
        const EntityId second = editor.Window->Selected();
        editor.Run(Command::SelectNext);
        const EntityId wrapped = editor.Window->Selected();
        editor.Run(Command::SelectPrevious);

        CHECK(first == jet);
        CHECK(second == gate);
        CHECK(wrapped == jet);
        CHECK(editor.Window->Selected() == gate);
    }

    TEST_CASE("MenuSelectNextInAnEmptyWorldSelectsNothing")
    {
        Editor editor;

        editor.Run(Command::SelectNext);

        CHECK(editor.Window->Selected() == EntityId{});
    }

    TEST_CASE("MenuCopiesTheSelectedEntitysNameTransformAndMesh")
    {
        Editor editor;
        const EntityId jet = editor.Named("Jet");
        editor.World.Add<bfrost::Transform>(jet, {.Position = {1.0F, 2.0F, 3.0F}});
        editor.World.Add<bfrost::world::Shape>(jet, {});
        editor.Run(Command::SelectNext);

        const EditorRequests name = editor.Run(Command::CopyEntityName);
        const EditorRequests transform = editor.Run(Command::CopyTransform);
        const EditorRequests mesh = editor.Run(Command::CopyMeshName);

        CHECK(name.Clipboard == "Jet");
        CHECK(transform.Clipboard == "position 1.00 2.00 3.00, rotation 0.00 0.00 0.00, scale 1.00 1.00 1.00");
        CHECK(mesh.Clipboard == "Box");
    }

    TEST_CASE("MenuCopyWithNothingSelectedAsksForNothing")
    {
        Editor editor;

        const EditorRequests copied = editor.Run(Command::CopyEntityName);

        CHECK(copied.Clipboard.empty());
        CHECK_FALSE(copied.IsQuitting);
    }

    TEST_CASE("MenuQuitAndAssetsPathReachTheApplicationOnce")
    {
        Editor editor;

        const EditorRequests path = editor.Run(Command::CopyAssetsPath);
        const EditorRequests quit = editor.Run(Command::Quit);
        const EditorRequests after = editor.Window->TakeRequests();

        CHECK(std::filesystem::path(path.Clipboard) == std::filesystem::absolute("assetsSrc"));
        CHECK(quit.IsQuitting);
        CHECK_FALSE(after.IsQuitting);
    }

    TEST_CASE("MenuFileQuitWorksWithTheMouse")
    {
        Editor editor;
        bool isQuitting = false;

        for (bfrost::f32 y = 40.0F; y < 220.0F && !isQuitting; y += 8.0F)
        {
            editor.Click({60.0F, 15.0F});
            editor.Click({80.0F, y});
            isQuitting = editor.Window->TakeRequests().IsQuitting;
        }

        CHECK(isQuitting);
    }

    TEST_CASE("MenuSaveLayoutWritesItsOwnFileAndLeavesThePersonalFileAlone")
    {
        const Folder folder{"bfrostEditorSave"};
        const std::string personal = "[look]\ntheme = light\n[panels]\nhidden = console\n";
        folder.Write("editorUser.ini", personal);
        EditorSettings settings;
        settings.Folder = folder.Path;
        settings.Layout.Hidden = {PanelId::Statistics};
        Editor editor{settings};
        editor.Draw();

        editor.Run(Command::SaveLayout);
        const EditorSettings saved = bfrost::editor::LoadEditorSettings(folder.Path);

        CHECK(folder.Read("editorUser.ini") == personal);
        CHECK(saved.Colours == bfrost::editor::Theme::Light);
        CHECK(saved.Layout.Hidden == std::vector<PanelId>{PanelId::Statistics});
        CHECK(static_cast<double>(saved.Layout.LeftWidth) == doctest::Approx(0.219).epsilon(0.05));
        CHECK(static_cast<double>(saved.Layout.HierarchyHeight) == doctest::Approx(0.472).epsilon(0.05));
        CHECK(static_cast<double>(saved.Layout.BottomHeight) == doctest::Approx(0.338).epsilon(0.05));
        CHECK(static_cast<double>(saved.Layout.ConsoleWidth) == doctest::Approx(0.424).epsilon(0.05));
    }

    TEST_CASE("MenuForgetSavedLayoutGoesBackToTheFiles")
    {
        const Folder folder{"bfrostEditorForget"};
        folder.Write("editor.ini", "[panels]\nhidden = console\n");
        folder.Write("editorLayout.ini", "[panels]\nhidden = statistics\n");
        Editor editor{bfrost::editor::LoadEditorSettings(folder.Path)};
        editor.Draw();

        editor.Run(Command::ForgetLayout);

        CHECK_FALSE(std::filesystem::exists(folder.Path / "editorLayout.ini"));
        CHECK(bfrost::editor::LoadEditorSettings(folder.Path).Layout.Hidden == std::vector<PanelId>{PanelId::Console});
    }

    TEST_CASE("ContentBrowserSurvivesAFolderWithThousandsOfFiles")
    {
        const Folder folder{"bfrostEditorMany"};
        std::filesystem::create_directories(folder.Path / "assetsSrc");
        for (int number = 0; number < 5000; ++number)
        {
            std::ofstream(folder.Path / "assetsSrc" / (std::to_string(number) + ".glb"));
        }

        const std::filesystem::path before = std::filesystem::current_path();
        std::filesystem::current_path(folder.Path);
        Editor editor;

        editor.Draw();
        editor.Draw();
        editor.Draw();
        std::filesystem::current_path(before);

        CHECK(editor.Screen.Indices > 0);
    }

    TEST_CASE("MenuReloadAppliesTheChangedFile")
    {
        const Folder folder{"bfrostEditorReload"};
        folder.Write("editor.ini", "[look]\ntheme = dark\n");
        Editor editor{bfrost::editor::LoadEditorSettings(folder.Path)};
        editor.Draw();
        folder.Write("editor.ini", "[panels]\nhidden = console\n[look]\nuiScale = 2\n");
        const bfrost::Extent2 before = editor.Window->PictureSize({1280.0F, 720.0F});

        editor.Run(Command::ReloadSettings);
        editor.Draw();
        editor.Draw();
        const bfrost::Extent2 after = editor.Window->PictureSize({1280.0F, 720.0F});

        CHECK(after.Height < before.Height);
    }

    TEST_CASE("ViewportPutsNothingOverTheGamesPicture")
    {
        Editor editor;
        editor.Draw();
        editor.Draw();
        editor.Draw();

        const bool isTakenLowLeft = editor.Hover({320.0F, 455.0F});
        const bool isTakenTopLeft = editor.Hover({320.0F, 150.0F});

        CHECK_FALSE(isTakenLowLeft);
        CHECK_FALSE(isTakenTopLeft);
    }

    TEST_CASE("DoubleClickingATextFileOpensTheViewerOverTheGame")
    {
        const Folder folder{"bfrostEditorViewer"};
        std::filesystem::create_directories(folder.Path / "assetsSrc");
        std::ofstream(folder.Path / "assetsSrc" / "a.txt") << "hello";
        const std::filesystem::path before = std::filesystem::current_path();
        std::filesystem::current_path(folder.Path);
        Editor editor;
        editor.Draw();
        editor.Draw();
        editor.Draw();
        const bfrost::Vec2 tile{478.0F, 600.0F};

        editor.Click(tile);
        editor.Draw({.At = tile, .IsDown = true, .IsAvailable = true});
        editor.Draw({.At = tile, .IsAvailable = true});
        editor.Draw({.At = tile, .IsAvailable = true});
        const bool isOpen = editor.Hover({400.0F, 300.0F});

        std::filesystem::current_path(before);
        CHECK(isOpen);
    }

    TEST_CASE("MeshIsNamedByItsFileAndAShapeBuiltInCodeSaysSo")
    {
        const std::string box = bfrost::editor::MeshName("", {});
        const std::string file = bfrost::editor::MeshName("jet", {.Index = 3});
        const std::string built = bfrost::editor::MeshName("", {.Index = 4});

        CHECK(box == "Box");
        CHECK(file == "jet.mesh");
        CHECK(built == "Generated mesh");
    }

    TEST_CASE("TextFileIsReadByLinesWithControlCharactersRemoved")
    {
        const Folder folder{"bfrostEditorText"};
        folder.Write("a.ini", "[a]\r\nb = \x1b[31m\n\tc");

        const bfrost::editor::TextFile file = bfrost::editor::ReadTextFile(folder.Path / "a.ini");

        CHECK(file.Problem.empty());
        CHECK_FALSE(file.IsCut);
        CHECK(file.Lines == std::vector<std::string>{"[a]", "b =  [31m", "    c"});
    }

    TEST_CASE("TextFileThatIsBinaryMissingOrAFolderShowsAProblem")
    {
        const Folder folder{"bfrostEditorBinary"};
        folder.Write("a.txt", std::string_view("ab\0cd", 5));

        const bfrost::editor::TextFile binary = bfrost::editor::ReadTextFile(folder.Path / "a.txt");
        const bfrost::editor::TextFile missing = bfrost::editor::ReadTextFile(folder.Path / "b.txt");
        const bfrost::editor::TextFile directory = bfrost::editor::ReadTextFile(folder.Path);

        CHECK_FALSE(binary.Problem.empty());
        CHECK_FALSE(missing.Problem.empty());
        CHECK_FALSE(directory.Problem.empty());
        CHECK(binary.Lines.empty());
    }

    TEST_CASE("TextFileLongerThanTheLimitIsCut")
    {
        const Folder folder{"bfrostEditorLong"};
        folder.Write("a.txt", std::string(300'000, 'x'));

        const bfrost::editor::TextFile file = bfrost::editor::ReadTextFile(folder.Path / "a.txt");

        CHECK(file.IsCut);
        REQUIRE(file.Lines.size() == 1);
        CHECK(file.Lines.front().size() == bfrost::editor::TEXT_LIMIT);
    }

    TEST_CASE("OnlyTextNamesOpenInTheViewer")
    {
        const bool isIni = bfrost::editor::IsTextFile("config/engine.INI");
        const bool isModel = bfrost::editor::IsTextFile("assetsSrc/jet.glb");

        CHECK(isIni);
        CHECK_FALSE(isModel);
    }
}  // namespace
