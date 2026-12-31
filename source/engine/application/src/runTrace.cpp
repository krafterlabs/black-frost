#include "runTrace.h"

#include <base/diagnostics/logMacros.h>
#include <platform/process.h>

namespace bfrost::application
{
    namespace
    {
        constexpr u64 MICROSECONDS_A_SECOND = 1'000'000;
        constexpr u64 BYTES_A_MEGABYTE = 1'048'576;
    }  // namespace

    void RunTrace::Start(const TracedState& state, u64 loadMicroseconds, usize entities)
    {
        Last = state;
        StartMicroseconds = state.Microseconds;
        BFROST_LOG_INFO(Engine, "game started load_ms={} entities={} screen={:.0f}x{:.0f}", loadMicroseconds / 1'000,
                        entities, state.Screen.x, state.Screen.y);
    }

    void RunTrace::Frame(const TracedState& state, u64 slowerThanMicroseconds)
    {
        ++Frames;
        const u64 elapsed = state.Microseconds - Last.Microseconds;
        if (elapsed > slowerThanMicroseconds)
        {
            ++SlowFrames;
            if (SlowFrames == 1 || state.Microseconds - SlowLogMicroseconds >= MICROSECONDS_A_SECOND)
            {
                SlowLogMicroseconds = state.Microseconds;
                BFROST_LOG_WARN(Engine, "slow frame ms={}", elapsed / 1'000);
            }
        }

        if (state.IsFocused != Last.IsFocused)
        {
            BFROST_LOG_INFO(Engine, "window focus={}", state.IsFocused);
        }

        if (state.Screen.x != Last.Screen.x || state.Screen.y != Last.Screen.y)
        {
            BFROST_LOG_INFO(Engine, "screen resized width={:.0f} height={:.0f}", state.Screen.x, state.Screen.y);
        }

        if (state.IsCursorCaptured != Last.IsCursorCaptured)
        {
            BFROST_LOG_INFO(Engine, "cursor captured={}", state.IsCursorCaptured);
        }

        Last = state;
    }

    void RunTrace::End() const
    {
        BFROST_LOG_INFO(Engine, "game ended seconds={} frames={} slow_frames={} peak_memory_mb={}",
                        (Last.Microseconds - StartMicroseconds) / MICROSECONDS_A_SECOND, Frames, SlowFrames,
                        platform::PeakMemoryBytes() / BYTES_A_MEGABYTE);
    }

}  // namespace bfrost::application
