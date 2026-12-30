#include <platform/mainLoop.h>

#include <emscripten/emscripten.h>

namespace bfrost::platform
{
    namespace
    {
        struct Loop
        {
        public:
            FrameFn Frame = nullptr;
            void* User = nullptr;
        };

        void Tick(void* loop)
        {
            const Loop& active = *static_cast<Loop*>(loop);
            if (!active.Frame(active.User))
            {
                emscripten_cancel_main_loop();
            }
        }
    }  // namespace

    void RunMainLoop(FrameFn frame, void* user)
    {
        static Loop loop;
        loop = {frame, user};
        emscripten_set_main_loop_arg(Tick, &loop, 0, true);
    }

}  // namespace bfrost::platform
