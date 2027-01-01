#include "playback.h"

#include <utility>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 STEP_SECONDS = 1.0F / 60.0F;
    }  // namespace

    Command Playback::ReadKeys(const application::DebugPointer& pointer, bool isTyping)
    {
        const bool isUndo = pointer.IsCommandDown && pointer.IsUndoDown;
        const bool isPause = pointer.IsCommandDown && pointer.IsPauseDown;
        const bool isUndoPressed = isUndo && !WasUndo && !isTyping;
        WasUndo = isUndo;
        if (isPause && !WasPause)
        {
            Paused = !Paused;
        }

        WasPause = isPause;
        if (!isUndoPressed)
        {
            return Command::None;
        }

        return pointer.IsShiftDown ? Command::Redo : Command::Undo;
    }

    void Playback::Run(Command command)
    {
        if (command == Command::Play || command == Command::Pause)
        {
            Paused = command == Command::Pause;
        }
        else if (command == Command::Step)
        {
            IsStepAsked = true;
        }
    }

    std::optional<f32> Playback::UpdateSeconds(f32 elapsed)
    {
        if (!Paused)
        {
            return elapsed;
        }

        if (!std::exchange(IsStepAsked, false))
        {
            return std::nullopt;
        }

        return STEP_SECONDS;
    }

    bool Playback::IsPaused() const
    {
        return Paused;
    }

}  // namespace bfrost::editor
