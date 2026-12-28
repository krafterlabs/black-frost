---
title: "Platform: design"
description: "Low-level design of Platform: design."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Platform: design

> **Context**: Low-level design of Platform. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

> [!NOTE]
> **Not yet reviewed by the owner.** The interface below was written to fill a gap. It has not been compiled.

`platform` is the only module that asks the operating system or the browser for anything. One `Platform` object owns one window. No public header includes SDL or Emscripten.

## Module contract

| Item | Design |
|---|---|
| Responsibility | the only code that asks the operating system or browser: window, input, files, saved data, clock |
| May use | `core`, `math`; SDL3 (private) |
| Main types and ownership | `Platform` owns one window and is made by `Create` as a `unique_ptr` |
| Lifecycle | created first; `Run` takes over on the web |
| Errors | `Result` and tickets; missing is `NotFound`, other failures `IoFailed`; nothing throws |
| Threading | all calls from the main thread |
| Tests | headless 60 frames; window test; `../` paths fail; stopped-write test |
| Built at | [step 2](../plan/build-plan.md#steps-2-to-11) |

## Public headers

Under `engine/foundation/platform/include/engine/platform/`: `Platform.h` (the one class; window, input, files, saved data and clock are parts of it, not separate headers), `Types.h` (its plain structs and enums, and `OperatingSystem`), `Limits.h` (maximums).

## Backends

| Folder | Compiled for | Does |
|---|---|---|
| `src/sdl/` | Mac and web | window and input events through [SDL3](../build/libraries.md#sdl3) |
| `src/sdl/` | Mac only | files, saved data, main loop |
| `src/web/` | web only | fetch, browser storage, main loop through the browser's frame callback |
| `src/headless/` | every build | no window; used when `PlatformDesc::IsHeadless` is true. `run` is a plain loop that returns, on the web too; files still come from the target's own backend |

Headless is chosen at run time, so one test binary can do both.

## Interface

```cpp
namespace engine::platform {

struct PlatformDesc {
    std::string_view Title;
    Extent2 Size{1280, 720};
    bool IsResizable = true;
    bool IsHeadless = false;
    std::string_view DataRoot;      // folder or URL that Read() starts from
    std::string_view StorageName;   // separates one game's saved data from another's
};

enum class SurfaceKind : u8 { None, MetalLayer, CanvasSelector };
struct SurfaceHandle {              // what gpu needs to make a surface
    SurfaceKind Kind = SurfaceKind::None;
    void* Native = nullptr;         // MetalLayer: the layer
    std::string_view Selector;      // CanvasSelector: for example "#canvas"
};

struct Insets { u32 Left = 0, Top = 0, Right = 0, Bottom = 0; };
struct WindowState {
    Extent2 Pixels;                 // zero while minimised
    f32 PixelRatio = 1.0F;
    Insets SafeArea;
    bool IsHidden = false;
    bool IsFocused = true;
    bool IsReducedMotion = false;   // the system or browser setting
    bool IsQuitRequested = false;
};

enum class EventType : u8 {
    KeyDown, KeyUp, PointerDown, PointerUp, PointerMove, Wheel,
    GamepadAdded, GamepadRemoved, GamepadButtonDown, GamepadButtonUp, GamepadAxis
};
struct InputEvent {
    EventType Type{};
    u8 DeviceIndex = 0;                  // gamepad number, or touch point (0 is the mouse)
    u16 Code = 0;                   // key, button or axis; our own numbers, not SDL's
    Vec2 Position{};                // pointer in pixels, top-left origin; wheel: the delta
    f32 Value = 0.0F;               // axis, -1 to 1
};

enum class Backup : u8 { None, CopyOld };

using FrameFn = bool (*)(void* user, Ticks now);   // return false to stop

class Platform {
public:
    class Key {
        friend class Platform;
        Key() = default;
    };

    [[nodiscard]] static Result<std::unique_ptr<Platform>> Create(const PlatformDesc&);
    explicit Platform(Key);
    ~Platform();

    void Run(FrameFn, void* user);  // on the web the browser owns the loop; call it last, with a heap-allocated user
    void OnHidden(void (*handler)(void* user), void* user);   // runs inside the hidden event; frames stop after it

    void PumpEvents();              // once a frame, before Events()
    [[nodiscard]] std::span<const InputEvent> Events() const;
    [[nodiscard]] const WindowState& Window() const;
    [[nodiscard]] SurfaceHandle Surface() const;
    void SetFullscreen(bool);

    // Read-only game data. Never blocks.
    [[nodiscard]] Ticket Read(std::string_view path);
    [[nodiscard]] std::optional<Result<std::vector<std::byte>>> TakeRead(Ticket);   // empty until done

    // Saved data: saves and settings. The same shape, so the web can answer later.
    [[nodiscard]] Ticket Load(std::string_view key);                                // answer with TakeRead
    void Write(std::string_view key, std::span<const std::byte>, Backup);           // staged
    void Remove(std::string_view key);                                              // staged
    [[nodiscard]] Ticket Commit();
    [[nodiscard]] std::optional<Result<void>> TakeCommit(Ticket);                   // empty until durable

    [[nodiscard]] const TimeSource& Clock() const;

private:
    struct Impl;
    std::unique_ptr<Impl> Pimpl;
};

}  // namespace engine::platform
```

The saving half is four calls on `Platform`: `Load`, `Write`, `Remove` and `Commit`. [Runtime design](services.md#saving-on-the-web) says how they behave on the web.

## Rules and limits

- `Events()` is valid until the next `PumpEvents`. At most `MAX_INPUT_EVENTS`; extra pointer moves are merged first.
- A `Read` path is relative to `DataRoot`, with `/` separators. A `..` part or a leading `/` fails with `InvalidData`.
- A missing file or key answers `NotFound`; anything else that fails answers `IoFailed`. Nothing throws.
- `Commit` follows the [safe write](services.md#safe-write) order. `services` reads and checks the old save first, then passes `Backup::CopyOld` only if it is valid, so `platform` needs no file format.
- Keys are physical positions (`KeyDown` of the key where W is on a US keyboard), so bindings survive another layout.
- All calls are from the main thread.

## How you know it works

| Test | Passes when |
|---|---|
| headless program | 60 frames run, then `run` returns |
| `platform_window_test` | a window or canvas opens; keys and pointer print as events |
| path test | `../x` and `/x` fail |
| stopped write | after each step of the safe write, a loadable value remains |

## Decision: one class, SDL for window and input on both targets

- **What:** a concrete `Platform` class; the web build reuses `src/sdl/` for the window and input.
- **Why:** there is one implementation per build, and SDL already handles keys, touch and gamepads in the browser. Rejected: a virtual interface, and a second input layer written on the browser's own events.
- **How:** CMake picks the source files.
- **Impact:** the web build compiles SDL3.

## Not designed

- File and folder dialogs, clipboard and text input.

## Key takeaways

- One window, plain events, tickets for anything slow.
