#include "view/show.h"

#include <algorithm>
#include <cmath>

namespace rimerun
{
    using bfrost::f32;

    namespace
    {
        constexpr f32 CURSOR_EASE = 18.0F;
        constexpr f32 SCORE_EASE = 6.0F;
    }  // namespace

    void Show::Open()
    {
        const bool wasMuted = IsMuted;
        const f32 cursor = Cursor;
        *this = {};
        IsMuted = wasMuted;
        Cursor = cursor;
    }

    void Show::OpenResult()
    {
        IsOver = true;
        ResultAge = 0.0F;
        Countdown = 0.0F;
        Go = 0.0F;
        Pop = 0.0F;
    }

    void Show::Advance(f32 seconds, f32 choice, bfrost::u32 score)
    {
        Age += seconds;
        ResultAge += IsOver ? seconds : 0.0F;
        Cursor += (choice - Cursor) * std::min(seconds * CURSOR_EASE, 1.0F);
        Go = std::max(Go - seconds, 0.0F);
        Pop = std::max(Pop - seconds, 0.0F);
        Flash = std::max(Flash - seconds, 0.0F);
        Shake = Shake < 0.01F ? 0.0F : Shake * std::exp(-seconds * 5.0F);
        const f32 wanted = static_cast<f32>(score);
        Score += (wanted - Score) * std::min(seconds * SCORE_EASE, 1.0F);
        Score = std::abs(wanted - Score) < 1.0F ? wanted : Score;
    }

}  // namespace rimerun
