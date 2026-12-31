#pragma once

#include <base/types.h>

namespace rimerun
{

    struct Show
    {
    public:
        static constexpr bfrost::f32 COUNTDOWN_SECONDS = 3.0F;
        static constexpr bfrost::f32 GO_SECONDS = 0.9F;
        static constexpr bfrost::f32 POP_SECONDS = 1.2F;
        static constexpr bfrost::f32 FLASH_SECONDS = 0.45F;

        void Open();
        void OpenResult();
        void Advance(bfrost::f32 seconds, bfrost::f32 choice, bfrost::u32 score);

        bfrost::f32 Age = 0.0F;
        bfrost::f32 Cursor = 0.0F;
        bfrost::f32 Countdown = 0.0F;
        bfrost::f32 Go = 0.0F;
        bfrost::f32 Pop = 0.0F;
        bfrost::f32 Flash = 0.0F;
        bfrost::f32 Shake = 0.0F;
        bfrost::f32 ResultAge = 0.0F;
        bfrost::f32 Score = 0.0F;
        bool IsOver = false;
        bool IsReadingControls = false;
        bool IsNewBest = false;
        bool IsMuted = false;
    };

}  // namespace rimerun
