#pragma once

#include <base/types.h>
#include <math/types/types.h>

namespace bfrost::application
{

    struct TracedState
    {
    public:
        u64 Microseconds = 0;
        Vec2 Screen{0.0F, 0.0F};
        bool IsFocused = true;
        bool IsCursorCaptured = false;
    };

    class RunTrace
    {
    public:
        void Start(const TracedState& state, u64 loadMicroseconds, usize entities);
        void Frame(const TracedState& state, u64 slowerThanMicroseconds);
        void End() const;

    private:
        TracedState Last;
        u64 StartMicroseconds = 0;
        u64 SlowLogMicroseconds = 0;
        u64 Frames = 0;
        u64 SlowFrames = 0;
    };

}  // namespace bfrost::application
