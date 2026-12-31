#include "picture.h"

#include <base/diagnostics/logMacros.h>

#include <rlgl.h>

namespace bfrost::raylib
{

    Picture::~Picture()
    {
        if (Target.id != 0)
        {
            UnloadRenderTexture(Target);
        }
    }

    bool Picture::Open(Extent2 size)
    {
        const bool isSame = Target.id != 0 && static_cast<u32>(Target.texture.width) == size.Width &&
                            static_cast<u32>(Target.texture.height) == size.Height;
        if (!isSame)
        {
            if (Target.id != 0)
            {
                UnloadRenderTexture(Target);
            }

            Target = LoadRenderTexture(static_cast<int>(size.Width), static_cast<int>(size.Height));
            if (Target.id != 0)
            {
                SetTextureFilter(Target.texture, TEXTURE_FILTER_BILINEAR);
            }
            else
            {
                BFROST_LOG_ERROR(Engine, "picture not made width={} height={}", size.Width, size.Height);
            }
        }

        IsDrawing = Target.id != 0;
        return IsDrawing;
    }

    void Picture::Close()
    {
        if (!IsDrawing)
        {
            return;
        }

        rlDrawRenderBatchActive();
        rlColorMask(false, false, false, true);
        DrawRectangle(0, 0, Target.texture.width, Target.texture.height, {0, 0, 0, 255});
        rlDrawRenderBatchActive();
        rlColorMask(true, true, true, true);
        EndTextureMode();
        IsDrawing = false;
        ClearBackground({22, 22, 24, 255});
    }

}  // namespace bfrost::raylib
