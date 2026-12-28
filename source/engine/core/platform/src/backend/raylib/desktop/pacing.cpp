#include "../pacing.h"

#include <raylib.h>

namespace bfrost::platform {

    void PaceFrames(u32 framesPerSecond) {
        SetTargetFPS(static_cast<int>(framesPerSecond));
    }

    bool IsCloseRequested() {
        return WindowShouldClose();
    }

}  // namespace bfrost::platform
