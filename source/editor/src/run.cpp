#include "editorWindow.h"
#include "settingsFile.h"

#include <base/version.h>
#include <runtime/run.h>

#include <engine.h>

#include <memory>
#include <utility>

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
        const platform::WindowDesc desc = ReadWindow(settings, title);
        std::unique_ptr<platform::Window> window = platform::Window::Create(desc);
        if (!window)
        {
            BFROST_LOG_ERROR(Engine, "window not opened width={} height={}", desc.Size.Width, desc.Size.Height);
            return 1;
        }

        application::Services services{.Window = std::move(window),
                                       .Renderer = renderer::Renderer::Create(),
                                       .Audio = audio::Audio::Create(look.Volume),
                                       .Assets = assets::AssetPack::LoadFromFile("assets.pack"),
                                       .Editor = editor::MakeEditor(look)};

        const auto application = std::make_unique<application::Application>(std::move(services), std::move(game),
                                                                            ReadMaxFrameSeconds(settings));
        application->Run();
        return 0;
    }

}  // namespace bfrost::runtime
