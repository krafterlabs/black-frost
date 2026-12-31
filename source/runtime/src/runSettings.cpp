#include <platform/programFolder.h>
#include <runtime/run.h>

#include <engine.h>

#include <algorithm>
#include <limits>
#include <string>
#include <system_error>

namespace bfrost::runtime
{
    namespace
    {
        constexpr u32 MAX_WINDOW_SIZE = 16'384;

        constexpr u32 MAX_FRAME_RATE = static_cast<u32>(std::numeric_limits<i32>::max());

        u32 ReadSize(const Config& settings, std::string_view key, u32 fallback)
        {
            const u32 size = settings.ReadU32("window", key, fallback);
            if (size == 0 || size > MAX_WINDOW_SIZE)
            {
                BFROST_LOG_WARN(Engine, "window setting out of range key={} min=1 max={}", key, MAX_WINDOW_SIZE);
                return fallback;
            }

            return size;
        }
    }  // namespace

    std::filesystem::path ResourceFolder(const std::filesystem::path& programFolder)
    {
        const std::filesystem::path contents = programFolder.parent_path();
        if (programFolder.filename() != "MacOS" || contents.filename() != "Contents")
        {
            return {};
        }

        return contents / "Resources";
    }

    void EnterResourceFolder()
    {
        const std::filesystem::path resources = ResourceFolder(platform::ProgramFolder());
        if (resources.empty())
        {
            return;
        }

        std::error_code unreadable;
        std::filesystem::current_path(resources, unreadable);
        if (unreadable)
        {
            BFROST_LOG_ERROR(Engine, "resource folder not entered reason={}", unreadable.message());
        }
    }

    platform::WindowDesc ReadWindow(const Config& settings, std::string_view title)
    {
        platform::WindowDesc desc;
        desc.Title = std::string(title);
        desc.Size.Width = ReadSize(settings, "width", desc.Size.Width);
        desc.Size.Height = ReadSize(settings, "height", desc.Size.Height);
        const u32 frameRate = settings.ReadU32("window", "fps", desc.FrameRate);
        if (frameRate > MAX_FRAME_RATE)
        {
            BFROST_LOG_WARN(Engine, "window setting out of range key=fps min=0 max={}", MAX_FRAME_RATE);
        }
        else
        {
            desc.FrameRate = frameRate;
        }

        desc.VSync = settings.ReadBool("window", "vsync", desc.VSync);
        desc.AntiAliasing = settings.ReadBool("window", "antiAliasing", desc.AntiAliasing);
        desc.HighDpi = settings.ReadBool("window", "highDpi", desc.HighDpi);
        return desc;
    }

    f32 ReadMaxFrameSeconds(const Config& settings)
    {
        const f32 seconds =
            settings.ReadF32("time", "maxFrameSeconds", application::Application::DEFAULT_MAX_FRAME_SECONDS);
        return std::max(seconds, 0.001F);
    }

    application::DebugStyle ReadDebugStyle(const Config& settings)
    {
        using application::DebugStyle;
        const DebugStyle fallback;
        const std::string theme = settings.Find("tools", "theme").value_or("dark");
        if (theme != "dark" && theme != "light")
        {
            BFROST_LOG_WARN(Engine, "tools setting unknown key=theme value={} allowed=dark,light", theme);
        }

        return {.Scale = std::clamp(settings.ReadF32("tools", "uiScale", fallback.Scale), DebugStyle::MIN_SCALE,
                                    DebugStyle::MAX_SCALE),
                .Theme = theme == "light" ? application::DebugTheme::Light : application::DebugTheme::Dark};
    }

}  // namespace bfrost::runtime
