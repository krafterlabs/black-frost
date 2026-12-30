#pragma once

#include <base/types.h>

namespace bfrost::raylib
{

    void PaceFrames(u32 framesPerSecond);
    bool IsCloseRequested();
    unsigned int SizingFlags();

}  // namespace bfrost::raylib
