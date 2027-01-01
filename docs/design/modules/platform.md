---
title: "platform: window, input, files and clock"
description: "The one class between the engine and the operating system or browser."
updatedAt: 2027-01-01
---

# platform: window, input, files and clock

> **Context**: The one class between the engine and the operating system or browser. Up: [start here](../start-here.md).

## The short answer

> [!NOTE]
> **Not yet reviewed by the owner.** The interface below was written to fill a gap. It has not been compiled.

`platform` is the only module that asks the operating system or the browser for anything. One `Platform` object owns one window and reports input as plain events. Anything slow, such as reading a file, returns a ticket that you check later. No public header includes SDL or Emscripten.

## Module contract

| Item | Design |
|---|---|
| Responsibility | the only code that asks the operating system or browser: window, input, files, saved data, clock |
| Libraries | GLFW, in an adapter (not built; raylib today) |
| Main types and ownership | `Platform` owns one window and is made by `Create` as a `unique_ptr` |
| Lifecycle | created first; `Run` takes over on the web |
| Errors | `Result` and tickets; missing is `NotFound`, other failures `IoFailed`; nothing throws |
| Threading | all calls from the main thread |
| Tests | headless 60 frames; window test; `../` paths fail; stopped-write test |
| Built at | [step 2](../plan/build-plan.md#steps-2-to-11) |

## Public headers

Under `source/engine/core/platform/include/platform/`: `platform.h` (the one class; window, input, files, saved data and clock are parts of it, not separate headers), `types.h` (its plain structs and enums, and `OperatingSystem`), `limits.h` (maximums).

Built today: `window.h` has `WindowDesc`, what `Window::Create`, defined by [the adapter](../build/layout.md#decision-the-runtime-and-games-call-only-the-engine-and-cmake-chooses-the-adapter), needs: the title, the size (1280 by 720), the frame rate (0, uncapped), `VSync` (on), `AntiAliasing` (4x MSAA, on) and `HighDpi` (on). The raylib adapter does not let the player shrink the window below half that size. Main thread only.

Also built: `input.h`, `mainLoop.h` (Mac and web), `process.h`, `programFolder.h` and `childProcess.h`, which starts one program without a shell and reads its output.

## Adapters and platform folders

Designed, not built. The window and input move from raylib to GLFW, in an adapter ([decision 113](../build/layout.md#decision-code-over-a-library-lives-in-sourceadapters), [own renderer](own-renderer.md)); `web/` and `headless/` stay in `platform`. The SDL3 design below is superseded.

| Folder | Compiled for | Does |
|---|---|---|
| `source/adapters/openGl/` | Mac and web | window, input and the OpenGL context through GLFW |
| `src/web/` | web only | fetch, browser storage, main loop through the browser's frame callback |
| `src/headless/` | every build | no window; used when `PlatformDesc::IsHeadless` is true. `run` is a plain loop that returns, on the web too; files still come from the target's own folder |

Headless is chosen at run time, so one test binary can do both.

## Interface

```cpp
namespace bfrost::platform {

struct PlatformDesc {
public:
    std::string_view Title;
    Extent2 Size{1280, 720};
    bool IsResizable = true;
    bool IsHeadless = false;
    std::string_view DataRoot;      // folder or URL that Read() starts from
    std::string_view StorageName;   // separates one game's saved data from another's
};

enum class SurfaceKind : u8 { None, MetalLayer, CanvasSelector };
struct SurfaceHandle {              // what gpu needs to make a surface
public:
    SurfaceKind Kind = SurfaceKind::None;
    void* Native = nullptr;         // MetalLayer: the layer
    std::string_view Selector;      // CanvasSelector: for example "#canvas"
};

struct Insets { public: u32 Left = 0, Top = 0, Right = 0, Bottom = 0; };
struct WindowState {
public:
    Extent2 Pixels;                 // zero while minimised
    f32 PixelRatio = 1.0F;
    Insets SafeArea;
    bool IsHidden = false;
    bool IsFocused = true;
    bool IsReducedMotion = false;   // the system or browser setting
    bool IsQuitRequested = false;
};

enum class EventType : u8 {
    KeyDown, KeyUp, PointerDown, PointerUp, PointerMove, Wheel
};
struct InputEvent {
public:
    EventType Type{};
    u8 DeviceIndex = 0;                  // 0 is the mouse
    u16 Code = 0;                   // key or button; our own numbers, not SDL's
    Vec2 Position{};                // pointer in pixels, top-left origin; wheel: the delta
};

enum class Backup : u8 { None, CopyOld };

using FrameFn = bool (*)(void* user, Ticks now);   // return false to stop

class Platform {
public:
    class Key {
    private:
        friend class Platform;
        Key() = default;
    };

    static Result<std::unique_ptr<Platform>> Create(const PlatformDesc&);
    explicit Platform(Key);
    ~Platform();

    void Run(FrameFn, void* user);  // on the web the browser owns the loop; call it last, with a heap-allocated user
    void OnHidden(void (*handler)(void* user), void* user);   // runs inside the hidden event; frames stop after it

    void PumpEvents();              // once a frame, before Events()
    std::span<const InputEvent> Events() const;
    const WindowState& Window() const;
    SurfaceHandle Surface() const;
    void SetFullscreen(bool);

    // Read-only game data. Never blocks.
    Ticket Read(std::string_view path);
    std::optional<Result<std::vector<std::byte>>> TakeRead(Ticket);                 // empty until done

    // Saved data: saves and settings. The same shape, so the web can answer later.
    Ticket Load(std::string_view key);                                              // answer with TakeRead
    void Write(std::string_view key, std::span<const std::byte>, Backup);           // staged
    void Remove(std::string_view key);                                              // staged
    Ticket Commit();
    std::optional<Result<void>> TakeCommit(Ticket);                                 // empty until durable

    const TimeSource& Clock() const;

private:
    struct Impl;
    std::unique_ptr<Impl> Pimpl;
};

}  // namespace bfrost::platform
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

## Not designed

- File and folder dialogs, clipboard and text input.

## Decision: one class, SDL for window and input on both targets

> Superseded for window and input by [our own renderer on GLFW and OpenGL](own-renderer.md#decision-our-own-renderer-on-glfw-and-opengl). The SDL3 interface above is not being built.

- **What:** a concrete `Platform` class; the web build reuses `src/sdl/` for the window and input.
- **Why:** there is one implementation per build, and SDL already handles keys and touch in the browser. Rejected: a virtual interface, and a second input layer written on the browser's own events.
- **How:** CMake picks the source files.
- **Impact:** the web build compiles SDL3.

## Decision: one button table with GLFW's numbers

- **What:** every key and mouse button is one `platform::Button`. Keys carry GLFW's numbers; mouse buttons sit above them.
- **Why:** you chose this on 2026-12-29, so input is not extended key by key. Rejected: our own short enums and a translation table per library, which this replaces.
- **How:** [input.h](../../../source/engine/core/platform/include/platform/input.h); raylib uses the same key numbers, so its back end only subtracts an offset.
- **Impact:** a back end on a library with other numbers needs a table.

## Decision: the desktop window is resizable and uses every screen pixel

Replaced in part by [the next decision](#decision-anti-aliasing-and-high-pixel-density-are-settings): pixel density is now a setting.

- **What:** on the desktop the window can always be resized and is drawn at the screen's pixel density. The web canvas keeps the size the page gives it.
- **Why:** you asked for resizable windows, and the main machine has a Retina screen. Rejected: an `engine.ini` key, since nothing needs a fixed window; resizing on the web, which would replace the page's 16 by 9 layout.
- **How:** `SizingFlags` in [the adapter](../../../source/adapters/raylib/src/desktop/pacing.cpp) returns the desktop or web flags. The 3D picture and the HUD read the current size each frame, and there is no fixed-size render target. A packaged Mac app declares `NSHighResolutionCapable`.
- **Impact:** HUD sizes follow the screen height; a narrow window shows less to the sides. Not yet watched on a screen.

## Decision: anti-aliasing and high pixel density are settings

- **What:** `[window] antiAliasing` (4x MSAA) and `highDpi` in `config/engine.ini`, both on by default and read once, before the window opens. The web build ignores `highDpi`.
- **Why:** full screen on a Retina Mac halves the frame rate of Rime Run, and the graphics chip is the likely limit; this is not proved. Rejected: keeping both always on. Changing them while the game runs, since both are set when the window is made.
- **How:** `Window::Create` in [the adapter](../../../source/adapters/raylib/src/window.cpp) adds the MSAA flag, and `SizingFlags` the pixel density flag.
- **Impact:** edges look more jagged without anti-aliasing and the picture softer without high density. A change needs a restart. Frame times with each off are not measured.
