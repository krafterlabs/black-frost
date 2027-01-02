#include "playback.h"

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
        const bool isSave = pointer.IsCommandDown && pointer.IsSaveDown;
        const bool isSavePressed = isSave && !WasSave;
        WasSave = isSave;
        const bool isUndoPressed = isUndo && !WasUndo && !isTyping;
        WasUndo = isUndo;
        if (isPause && !WasPause)
        {
            Paused = !Paused;
            Stopped = Stopped && Paused;
            StepsAsked = Paused ? StepsAsked : 0;
        }

        WasPause = isPause;
        if (isSavePressed)
        {
            return Command::SaveScene;
        }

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
            Stopped = Stopped && Paused;
            StepsAsked = Paused ? StepsAsked : 0;
        }
        else if (command == Command::Step)
        {
            StepsAsked = 1;
            Stopped = false;
        }
        else if (command == Command::Stop && !Stopped)
        {
            Paused = true;
            StepsAsked = 1;
            Stopped = true;
        }
    }

    std::optional<f32> Playback::UpdateSeconds(f32 elapsed)
    {
        if (!Paused)
        {
            return elapsed;
        }

        if (StepsAsked == 0)
        {
            return std::nullopt;
        }

        --StepsAsked;
        return STEP_SECONDS;
    }

    bool Playback::IsStopped() const
    {
        return Stopped;
    }

    bool Playback::IsPaused() const
    {
        return Paused;
    }

}  // namespace bfrost::editor
