#pragma once

#include "command.h"

#include <application/debugReport.h>
#include <math/types/types.h>

#include <optional>

namespace bfrost::editor
{

    class Playback
    {
    public:
        Command ReadKeys(const application::DebugPointer& pointer, bool isTyping);
        void Run(Command command);
        std::optional<f32> UpdateSeconds(f32 elapsed);
        bool IsPaused() const;
        bool IsStopped() const;

    private:
        bool Paused = false;
        bool Stopped = false;
        bool IsStepAsked = false;
        bool WasUndo = false;
        bool WasPause = false;
        bool WasSave = false;
    };

}  // namespace bfrost::editor
