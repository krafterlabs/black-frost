#include <base/version.h>
#include <runtime/run.h>

#include <engine.h>

#include <filesystem>
#include <memory>
#include <system_error>
#include <utility>

namespace bfrost::runtime
{
    namespace
    {
        application::EditorSettings LoadEditorSettings()
        {
            Config settings;
            if (!settings.Load("config/editor.ini"))
            {
                BFROST_LOG_WARN(Engine, "editor settings are missing or have a bad line");
            }

            std::error_code unreadable;
            if (std::filesystem::exists("config/editorUser.ini", unreadable) && !settings.Load("config/editorUser.ini"))
            {
                BFROST_LOG_WARN(Engine, "editor user settings have a bad line");
            }

            return application::ReadEditorSettings(settings);
        }
    }  // namespace

    int Run(std::string_view title, std::unique_ptr<application::Game> game)
    {
        EnterResourceFolder();
        Config settings;
        LoadEngineSettings(settings);
        const application::EditorSettings editor = LoadEditorSettings();
        Log::Instance().KeepLines(editor.LogLines);
        BFROST_LOG_INFO(Engine, "blackfrost editor version={} commit={} build={} platform={}", VERSION, COMMIT,
                        BUILD_KIND, PLATFORM);
        const platform::WindowDesc desc = ReadWindow(settings, title);
        std::unique_ptr<platform::Window> window = platform::Window::Create(desc);
        if (!window)
        {
            BFROST_LOG_ERROR(Engine, "window not opened width={} height={}", desc.Size.Width, desc.Size.Height);
            return 1;
        }

        application::Services services{.Window = std::move(window),
                                       .Renderer = renderer::Renderer::Create(),
                                       .Audio = audio::Audio::Create(settings.ReadF32("audio", "volume", 1.0F)),
                                       .Assets = assets::AssetPack::LoadFromFile("assets.pack"),
                                       .Editor = application::EditorWindow::Create(ReadDebugStyle(settings), editor)};

        const auto application = std::make_unique<application::Application>(std::move(services), std::move(game),
                                                                            ReadMaxFrameSeconds(settings));
        application->Run();
        return 0;
    }

}  // namespace bfrost::runtime
