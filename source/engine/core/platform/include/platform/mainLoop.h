#pragma once

namespace bfrost::platform {

    using FrameFn = bool (*)(void* user);

    void RunMainLoop(FrameFn frame, void* user);

}  // namespace bfrost::platform
