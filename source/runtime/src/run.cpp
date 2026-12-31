#include "debugWindow.h"
#include "splash.h"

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
        BFROST_LOG_INFO(Engine, "blackfrost version={} commit={} build={} platform={}", VERSION, COMMIT, BUILD_KIND,
                        PLATFORM);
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
                                       .Debug = MakeDebugWindow(ReadDebugStyle(settings))};

        const auto application = std::make_unique<application::Application>(
            std::move(services), AddSplash(std::move(game)), ReadMaxFrameSeconds(settings));
        application->Run();
        return 0;
    }

}  // namespace bfrost::runtime
