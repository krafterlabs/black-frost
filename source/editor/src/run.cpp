#include "editorWindow.h"
#include "hub/hubWindow.h"
#include "hub/runHub.h"
#include "settingsFile.h"

#include <base/version.h>
#include <runtime/run.h>

#include <engine.h>

#include <filesystem>
#include <memory>
#include <utility>

namespace bfrost::editor
{
    namespace
    {
        class NoGame final : public application::Game
        {
        public:
            void OnStart(application::GameContext&) override {}

            void OnUpdate(application::GameContext&, f32) override {}
        };

        template <typename MakeWindow>
        int Show(std::string_view title, const Config& settings, std::unique_ptr<application::Game> game, f32 volume,
                 MakeWindow&& make)
        {
            const platform::WindowDesc desc = runtime::ReadWindow(settings, title);
            application::Services services;
            services.Window = platform::Window::Create(desc);
            if (!services.Window)
            {
                BFROST_LOG_ERROR(Engine, "window not opened width={} height={}", desc.Size.Width, desc.Size.Height);
                return 1;
            }

            services.Renderer = renderer::Renderer::Create();
            services.Audio = audio::Audio::Create(volume);
            services.Assets = assets::AssetPack::LoadFromFile("assets.pack");
            services.Editor = make();
            const auto application = std::make_unique<application::Application>(std::move(services), std::move(game),
                                                                                runtime::ReadMaxFrameSeconds(settings));
            application->Run();
            return 0;
        }
    }  // namespace

    int RunHub()
    {
        Config settings;
        LoadEngineSettings(settings);
        const EditorSettings look = LoadEditorSettings("config");
        Config project;
        project.Load("config/editorProject.ini");
        const std::filesystem::path root = project.Find("project", "root").value_or("");
        if (!root.is_absolute())
        {
            BFROST_LOG_ERROR(Engine, "projects not found: open the hub with ./bfrost hub");
            return 1;
        }

        return Show("Blackfrost projects", settings, std::make_unique<NoGame>(), 0.0F,
                    [&] { return MakeHub(look, root); });
    }

}  // namespace bfrost::editor

namespace bfrost::runtime
{
    int Run(std::string_view title, std::unique_ptr<application::Game> game)
    {
        EnterResourceFolder();
        Config settings;
        LoadEngineSettings(settings);
        editor::EditorSettings look = editor::LoadEditorSettings("config");
        look.Title = title;
        look.Volume = settings.ReadF32("audio", "volume", 1.0F);
        Log::Instance().KeepLines(look.LogLines);
        BFROST_LOG_INFO(Engine, "blackfrost editor version={} commit={} build={} platform={}", VERSION, COMMIT,
                        BUILD_KIND, PLATFORM);
        return editor::Show(title, settings, std::move(game), look.Volume, [&] { return editor::MakeEditor(look); });
    }

}  // namespace bfrost::runtime
