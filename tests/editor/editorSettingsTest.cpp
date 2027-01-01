#include "../application/fakeRenderer.h"
#include "editorWindow.h"
#include "settingsFile.h"
#include "settingsForm.h"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace
{
    using bfrost::editor::Command;
    using bfrost::editor::Form;
    using bfrost::editor::FormKind;
    using bfrost::editor::LoadForm;
    using bfrost::editor::SaveForm;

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

    bfrost::usize At(const Form& form, std::string_view section, std::string_view key)
    {
        bfrost::usize at = 0;
        while (at < form.Fields.size() && (form.Fields[at].Section != section || form.Fields[at].Key != key))
        {
            ++at;
        }

        REQUIRE((at < form.Fields.size()));
        return at;
    }

    TEST_CASE("EngineFormShowsTheProjectValueAndTheOwnValue")
    {
        const Folder folder{"bfrostFormLoad"};
        folder.Write("engine.ini", "[window]\nwidth = 1280\n");
        folder.Write("user.ini", "[window]\nwidth = 1600\n");

        const Form form = LoadForm(folder.Path, FormKind::Engine);
        const bfrost::usize width = At(form, "window", "width");

        CHECK(form.Base[width] == "1280");
        CHECK(form.Values[width] == "1600");
        CHECK(form.Values[At(form, "window", "vsync")] == "true");
    }

    TEST_CASE("ReloadingTheSettingsAppliesTheNewNumberOfUndoSteps")
    {
        const Folder folder{"bfrostUndoSteps"};
        folder.Write("editor.ini", "[edit]\nundoSteps = 1\n");
        bfrost::editor::EditorSettings settings;
        settings.Folder = folder.Path;
        FakeScreen screen;
        FakeRenderer renderer{screen};
        bfrost::world::World world;
        const auto window = bfrost::editor::MakeEditor(settings);
        const auto run = [&](Command command)
        {
            window->Run(command);
            window->Draw(world, {.FrameSeconds = 0.016F, .Screen = {1280.0F, 720.0F}}, 1, {}, renderer);
        };

        run(Command::ReloadSettings);
        run(Command::CreateEntity);
        const bfrost::world::EntityId made = window->Selected();
        run(Command::ToggleVisibility);
        run(Command::ToggleVisibility);
        run(Command::Undo);
        run(Command::Undo);

        CHECK(world.Find<bfrost::world::Shape>(made)->IsHidden);
    }

    TEST_CASE("FormKeepsValuesInRangeAndIgnoresJunk")
    {
        const Folder folder{"bfrostFormRange"};
        folder.Write("user.ini",
                     "[window]\nwidth = 999999\nheight = tall\n[audio]\nvolume = -3\n[logLevels]\ngame = loud\n");

        const Form form = LoadForm(folder.Path, FormKind::Engine);

        CHECK(form.Values[At(form, "window", "width")] == "16384");
        CHECK(form.Values[At(form, "window", "height")] == "720");
        CHECK(form.Values[At(form, "audio", "volume")] == "0");
        CHECK(form.Values[At(form, "logLevels", "game")] == "trace");
    }

    TEST_CASE("SavingWritesOnlyChangedValuesAndKeepsTheOtherLines")
    {
        const Folder folder{"bfrostFormSave"};
        folder.Write("engine.ini", "[window]\nwidth = 1280\nfps = 0\n");
        folder.Write("user.ini", "; mine\n[window]\nFPS = 30\n[mine]\nx = 1\n");
        Form form = LoadForm(folder.Path, FormKind::Engine);
        form.Values[At(form, "window", "fps")] = "0";
        form.Values[At(form, "window", "vsync")] = "false";
        form.Values[At(form, "time", "maxFrameSeconds")] = "0.25";

        const bool isSaved = SaveForm(folder.Path, form);
        const std::string text = folder.Read("user.ini");

        CHECK(isSaved);
        CHECK(text == "; mine\n[window]\nvsync = false\n[mine]\nx = 1\n[time]\nmaxFrameSeconds = 0.25\n");
        CHECK(folder.Read("engine.ini") == "[window]\nwidth = 1280\nfps = 0\n");
    }

    TEST_CASE("SavingRefusesToRewriteAnOverlongOwnFile")
    {
        const Folder folder{"bfrostFormLong"};
        const std::string text(bfrost::usize{300} * 1024, ';');
        folder.Write("user.ini", text);
        Form form = LoadForm(folder.Path, FormKind::Engine);
        form.Values[At(form, "window", "vsync")] = "false";

        const bool isSaved = SaveForm(folder.Path, form);

        CHECK_FALSE(isSaved);
        CHECK(folder.Read("user.ini") == text);
    }

    TEST_CASE("SavedEditorValueIsReadAtTheNextStart")
    {
        const Folder folder{"bfrostFormEditor"};
        folder.Write("editor.ini", "[text]\nfontSize = 13\n");
        Form form = LoadForm(folder.Path, FormKind::Editor);
        form.Values[At(form, "text", "fontSize")] = "18";

        SaveForm(folder.Path, form);

        CHECK(bfrost::editor::LoadEditorSettings(folder.Path).FontSize == 18.0F);
    }

    TEST_CASE("WideViewLayoutHidesTheSidePanelsAndIsSaved")
    {
        const Folder folder{"bfrostFormWide"};
        const auto window = bfrost::editor::MakeEditor({.Folder = folder.Path});
        FakeScreen screen;
        FakeRenderer renderer{screen};
        bfrost::world::World world;
        const auto draw = [&]
        {
            window->Draw(world, {.FrameSeconds = 0.016F, .Screen = {1280.0F, 720.0F}}, 1, {}, renderer);
        };

        window->Run(Command::WideLayout);
        draw();
        window->Run(Command::ShowSettings);
        draw();
        draw();

        CHECK(bfrost::editor::LoadEditorSettings(folder.Path).Layout.Hidden.size() == 4);
    }

}  // namespace
