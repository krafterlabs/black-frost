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

    unsigned int SizingFlags(bool isHighDpi)
    {
        const unsigned int density = isHighDpi ? FLAG_WINDOW_HIGHDPI : 0U;
        return FLAG_WINDOW_RESIZABLE | density;
    }

}  // namespace bfrost::raylib
