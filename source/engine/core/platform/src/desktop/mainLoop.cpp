#include <platform/mainLoop.h>

namespace bfrost::platform
{

    void RunMainLoop(FrameFn frame, void* user)
    {
        while (frame(user))
        {
        }
    }

}  // namespace bfrost::platform
