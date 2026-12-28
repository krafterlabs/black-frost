#include <runtime/run.h>

#include <engine.h>

#include <memory>
#include <string>
#include <utility>

namespace bfrost::runtime {
    namespace {
        u32 ReadSize(const Config& settings, std::string_view key, u32 fallback) {
            const u32 size = settings.ReadU32("window", key, fallback);
            if (size == 0) {
                BFROST_LOG_WARN(Game, "window {} must be above 0", key);
                return fallback;
            }
            return size;
        }
    }  // namespace

    platform::WindowDesc ReadWindow(const Config& settings, std::string_view title) {
        platform::WindowDesc desc;
        desc.Title = std::string(title);
        desc.Size.Width = ReadSize(settings, "width", desc.Size.Width);
        desc.Size.Height = ReadSize(settings, "height", desc.Size.Height);
        desc.FrameRate = settings.ReadU32("window", "fps", desc.FrameRate);
        desc.VSync = settings.ReadBool("window", "vsync", desc.VSync);
        return desc;
    }

    int Run(std::string_view title, std::unique_ptr<application::Game> game) {
        Config settings;
        if (!LoadEngineSettings(settings)) {
            BFROST_LOG_WARN(Game, "running with default settings");
        }
        std::unique_ptr<platform::Window> window = platform::Window::Create(ReadWindow(settings, title));
        if (!window) {
            BFROST_LOG_ERROR(Game, "no window could be opened");
            return 1;
        }
        const auto application = std::make_unique<application::Application>(
            std::move(window), renderer::Renderer::Create(), std::move(game),
            settings.ReadF32("input", "deadZone", application::InputActions::DEFAULT_DEAD_ZONE));
        application->Run();
        return 0;
    }

}  // namespace bfrost::runtime
