#pragma once

#include <base/types.h>

namespace bfrost::platform {

    void PaceFrames(u32 framesPerSecond);
    [[nodiscard]] bool IsCloseRequested();

}  // namespace bfrost::platform
