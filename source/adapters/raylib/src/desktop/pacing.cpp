#include "../pacing.h"

#include <raylib.h>

namespace bfrost::raylib
{

    void PaceFrames(u32 framesPerSecond)
    {
        SetTargetFPS(static_cast<int>(framesPerSecond));
    }

    bool IsCloseRequested()
    {
        return WindowShouldClose();
    }

    unsigned int SizingFlags()
    {
        return FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI;
    }

}  // namespace bfrost::raylib
