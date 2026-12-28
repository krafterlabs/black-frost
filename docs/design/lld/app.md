---
title: "app: start-up, loop, game interface and input"
description: "Low-level design of app: start-up, loop, game interface and input."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# app: start-up, loop, game interface and input

> **Context**: Low-level design of app. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

A small, non-blocking state machine. `app::Engine` owns every system, member order is shutdown order, your game is a `Game` object.

## Module contract

| Item | Design |
|---|---|
| Responsibility | start-up, loop, shutdown, the game interface and input actions |
| May use | every engine module except `remote` and `debug` |
| Main types and ownership | `Engine` owns all systems by value or `unique_ptr` |
| Lifecycle | start-up states in [the HLD](../architecture/hld.md#start-up); members destroyed bottom up |
| Errors | a lost device saves and reloads; any other start-up failure shows one message and stops |
| Threading | the loop and all game calls run on the main thread |
| Tests | a project outside the repository builds and runs on Mac and web; a replay gives the same state hash |
| Built at | [step 7](../plan/build-plan.md#steps-2-to-11); input actions at step 8 |

## Public headers

`engine/app/`: `Engine`, `Module`, `Game`, `GameContext`, `InputActions`, with `Layer`, `InputClaim` and `LayerContext`. Signatures are below. Members of `Engine` are shown as a sketch.

## Where modules meet

Early, uncompiled sketches; [renderer design](renderer.md) and [engine ownership](#engine-ownership) win where they differ. Add an interface only for two implementations or a test double.

```cpp
class Module {                       // framework/app; static library, no binary plugins
public:
    virtual ~Module() = default;
    virtual std::string_view Name() const = 0;
    virtual void RegisterTypes(reflect::TypeRegistry&) {}
    virtual void RegisterCommands(control::CommandRegistry&) {}
};
class Game : public Module {
public:
    virtual void Start(GameContext&) = 0;   // the few services a game may use
    virtual void FixedUpdate(GameContext&, float dt) = 0;
    virtual void Update(GameContext&, float dt) = 0;
    virtual void Save(reflect::Writer& out) const = 0;                                  // step 9
    [[nodiscard]] virtual Result<void> Load(reflect::Reader& in, u32 version) = 0;      // step 9
};
std::unique_ptr<Game> CreateGame(const ProjectDesc&);   // the one symbol a game supplies
```

Registered types and commands must not capture the `Game` (no `this`): a command receives the current game when it runs, because `StopGame` replaces the object.

The other interfaces are defined once, where they are designed: [`Renderer`, `RenderFrame` and `RenderPath`](renderer.md#the-public-api), and [`Command`](control.md#commands).

`AssetManager::Request<T>(AssetId)` returns a `Handle<T>` at once. Jobs have [no dependencies or barriers](jobs.md#ordering).

- Screenshot, play, pause and step need the renderer or frame loop, so `app` registers them.
- Queries and commands share one schema format. Scene commands address entities by saved ID; only an entity spawned during play, which has none, is named by its live `EntityId`.

## Engine ownership

`app::Engine` builds systems in dependency order and destroys them in reverse:

```cpp
struct Engine {                 // members are destroyed from the bottom up
    std::unique_ptr<platform::Platform> HostPlatform;   // Platform::Create makes it
    ProjectDesc Project;
    jobs::Scheduler Jobs;
    std::vector<std::byte> FrameBytes;    // backs FrameArena; sized once
    Arena FrameArena;
    app::Clock GameClock;
    app::InputActions Input;
    core::Metrics EngineMetrics;
    core::ConsoleVariables Variables;
    reflect::TypeRegistry Types;          // filled once, from engine modules and the game
    control::CommandRegistry Registry;
    control::CommandQueue Commands;
    std::unique_ptr<gpu::Device> GpuDevice;
    std::unique_ptr<renderer::Renderer> SceneRenderer;
    assets::AssetManager Assets;
    audio::Mixer Audio;
    physics::World2d Physics;
    core::TrackedResource SceneMemory;
    scene::World SceneWorld;              // World(SceneMemory)
    app::SceneLoader Scenes;
    Rng Random;
    bindings::Bindings SceneBindings;
    services::SaveStore Saves;            // step 9
    bindings::FrameData FrameData;       // its type is not designed yet
    Extent2 ScreenSize;
    bool IsRunning = false;
    app::SplashState Splash;              // runs before StartGame
    std::unique_ptr<Game> ActiveGame;
    std::unique_ptr<app::Layer> OverlayLayer;   // optional overlay; last, so destroyed first
};
```

On the web, `main` puts `Engine` on the heap and never destroys it, so the browser's frame callback never outlives it.

Declaration order is shutdown order. With background work that is not enough: a job group's owner, such as `AssetManager`, cancels and waits for it in its destructor.

## The loop

```cpp
void Engine::Frame(Ticks now) {
    HostPlatform->PumpEvents();
    GpuDevice->Poll();                                 // device and readback callbacks
    if (HostPlatform->Window().Pixels != ScreenSize) { ScreenSize = HostPlatform->Window().Pixels; SceneRenderer->Resize(ScreenSize); }
    Input.Collect(*HostPlatform);
    if (OverlayLayer) { Input.Ignore(OverlayLayer->Claim(HostPlatform->Events())); }   // before the game sees input
    Commands.Drain(Context);                       // the only place edits happen
    const int steps = GameClock.StepsDue(now, 4);      // 0 when paused, 1 for a single step
    for (int n = IsRunning ? steps : 0; n > 0; --n) {
        SceneWorld.KeepPreviousTransforms();
        ActiveGame->FixedUpdate(Context, GameClock.Step());
        SceneBindings.CopyWorldToPhysics();                // what the game wrote goes in
        Physics.Step(GameClock.Step());
        SceneBindings.CopyPhysicsToWorld();
        SceneBindings.AdvanceAnimation(GameClock.Step());   // sprite clips
        SceneWorld.ApplyDeferred();                        // DestroyLater, AddLater
    }
    if (IsRunning && (steps > 0 || !GameClock.IsPaused())) { ActiveGame->Update(Context, GameClock.FrameSeconds()); }
    SceneWorld.UpdateTransforms();
    SceneBindings.Build(FrameData, GameClock.Blend());
    if (OverlayLayer) {
        OverlayLayer->Update(OverlayContext);      // builds panels, posts commands
        OverlayLayer->ContributeViews(FrameData.Views);   // may add views and draw lists
    }
    SceneRenderer->Render(FrameData.Frame, FrameData.Views);
    Audio.Update();
    Assets.Pump();                                 // finished loads become visible
    SceneBindings.UploadAssets(Assets, *SceneRenderer);      // and reach the renderer
    FrameArena.Reset();
}
```

The layer is the only hook for tools. `app` defines it and knows nothing of [the overlay](debug.md#turning-it-on), which implements it:

```cpp
namespace engine::app {

struct InputClaim { bool IsKeyboardClaimed = false; bool IsPointerClaimed = false; };

struct LayerContext {                      // reads are const; writes are commands
    const scene::World& SceneWorld;
    const renderer::Renderer& SceneRenderer; // FrameStats(), with passes and GPU bytes
    const core::Metrics& EngineMetrics;
    const Clock& GameClock;
    const core::ConsoleVariables& Variables;
    const reflect::TypeRegistry& Types;
    std::span<const TrackedResource* const> Memory;
    control::CommandQueue& Commands;
};

class Layer {
public:
    virtual ~Layer() = default;
    [[nodiscard]] virtual InputClaim Claim(std::span<const platform::InputEvent> events) = 0;
    virtual void Update(LayerContext& context) = 0;
    virtual void ContributeViews(FixedVector<renderer::View, MAX_VIEWS>& views) = 0;
};

}  // namespace engine::app
```

`ContributeViews` gets the game's screen view and may change the list: set `Overlays`, retarget a view offscreen, or add views with their own camera. Views draw in order, so a view showing another's picture comes after it and the screen view last. A layer making textures or targets takes a `renderer::Renderer&` at construction; the context stays read-only.

`Engine` creates the `Game` at startup and registers its types and commands once, so scenes load before anything runs. `StartGame()` sets `IsRunning` and calls `Game::Start`. `StopGame()` clears it and replaces the `Game` with a new one from `CreateGame`, without registering again. While `IsRunning` is false there are no fixed steps and no `Update`, but the scene is still drawn. A player calls `StartGame()` once, after loading and after the [splash](#splash-screen-and-version-stamp) has finished.

`Engine::SetLayer(std::unique_ptr<app::Layer>)` hands over ownership. A layer's draw lists stay valid until the next `Update`.

Gameplay runs on fixed steps, drawing blends between the last two, and loads appear only at the end of a frame.

## GameContext

> **Not yet reviewed by the owner.** Added to fill a gap; not compiled.

The only services a game may use: references owned by `Engine`, valid for the run. No renderer, on purpose.

```cpp
namespace engine::app {

using ActionId = Id<struct ActionTag>;

class InputActions {                                  // the game sees only these queries
public:
    [[nodiscard]] ActionId Find(std::string_view name) const;   // invalid if game.json has none
    [[nodiscard]] bool IsPressed(ActionId) const;       // latched until one fixed step reads it
    [[nodiscard]] bool IsReleased(ActionId) const;
    [[nodiscard]] bool IsHeld(ActionId) const;
    [[nodiscard]] f32 Axis(ActionId) const;           // -1 to 1
};

class SceneLoader {
public:
    [[nodiscard]] Ticket Load(std::string_view path); // switches between frames
    [[nodiscard]] std::optional<Result<void>> Take(Ticket);
};

struct GameContext {
    scene::World& SceneWorld;
    const InputActions& Input;
    SceneLoader& Scenes;
    assets::AssetManager& Assets;
    audio::Mixer& Audio;
    const physics::World2d& Physics;                  // queries; movement goes through components
    Rng& Random;                                      // seeded and saved
    control::CommandQueue& Commands;                  // for quit and other outside edits
    services::SaveStore& Saves;                       // step 9
};

}  // namespace engine::app
```

## Input

Code: `engine/framework/app/src/input/`, from `platform` events. Step 8.

- A game reads **actions** (`jump`) and **axes** (`move`, -1 to 1), never keys. `game.json` maps them to keys, buttons, sticks and touch regions.
- `IsPressed` and `IsReleased` stay latched until one fixed step reads them; `IsHeld` is the current state.
- Order of claim: debug overlay, then game UI, then game actions.
- Gamepads are added and removed at run time; dead zone 0.2.
- Touch: up to 10 points, on-screen buttons as `ui` regions.
- Recording stores action values per step, which is what replay tests use.
- Deferred: a rebinding screen (first release to players), text input with an input method editor (first game that asks for a name).

## Splash screen and version stamp

Every game built with Blackfrost starts with the Blackfrost splash. This is a must. The splash shows no version number. It has no sound for now. Step 7.

![Blackfrost splash](../assets/blackfrost-splash.svg)

The file above loops every 6 s with a second of black, for preview. In a game it plays once, for 5 s, on a `#03060b` background, before the first game frame:

| Time | What happens | Drawn with |
|---|---|---|
| 0.0 to 0.8 s | the face appears; the six rim pieces slide in clockwise, turning slightly, and slow as they land | position, rotation, opacity |
| 1.0 to 1.4 s | the closed hexagon snaps: a short dip in size and the glow flashes | size, opacity |
| 1.1 to 1.7 s | the side spikes shoot up, then the taller centre spike | size |
| 1.6 to 2.6 s | the name, then `ENGINE`, rise a few pixels into place | position, opacity |
| 2.3 to 3.1 s | a light sweeps across the emblem, as 12 pre-drawn frames | 12 images |
| 2.7 to 4.4 s | the logo holds and drifts slightly closer | size |
| 4.4 to 5.0 s | it fades to black and hands over to the game | opacity |

### It cannot be removed

- The splash images and timing are compiled into the engine library. They are not game assets.
- `Engine` runs it before the first game frame, except in [headless runs](#splash-state-and-checks). No setting, API, build flag or manifest key skips, shortens or replaces it.
- `engine.py package` fails if a shipped game lacks it (step 10).
- Someone who has the engine's source can still edit it out. If the source is ever shared, the licence must require the splash.

The game loads behind the splash; a longer load holds the logo and delays the fade. With reduced motion on (`WindowState::IsReducedMotion`), show the still logo for 2 s.

### How it is drawn

The renderer only draws textured sprites with alpha blending, so the splash uses prepared images, one per moving part, in `assets/splash/`: `face`, `rim-0` to `rim-5`, `spike-left`, `spike-centre`, `spike-right`, `glow`, `wordmark` and `sweep-00` to `sweep-11`, all PNG. A build step decodes them and writes raw RGBA arrays into a `.cpp` file of the engine library. Movement is position, rotation, size and tint; there is no blur.

### Splash state and checks

`Engine` holds a `SplashState` that ends before `StartGame()`. It is skipped only when the platform is headless, so smoke, replay and image tests reach the game; this exception is **not yet confirmed by the owner**. A test with a window asserts that the game's first update comes after the splash ends. From step 10, `engine.py package` scans a shipped program for the splash's marker symbol.

### App icons

The files are in `assets/appIcons/`. The editor, tools and sample programs use the Blackfrost icon. A game supplies its own icon in its manifest; with none, the packager uses the Blackfrost one. Step 10.

| Target | Files |
|---|---|
| macOS app | `macos/blackfrost.icns` |
| Windows | `windows/blackfrost.ico` |
| Linux | `linux/`, 16 to 512 pixels |
| web | `web/`: favicon, touch icon, 192, 512 and maskable 512 |
| iOS | `ios/app-store-1024.png`, square and opaque |
| Android | `android/`: adaptive foreground and background, store icon |

### Version stamp

The version has one source: `project(engine VERSION 0.1.0 ...)` in the root `CMakeLists.txt`, with `0.1.0` as the proposed first number (`MAJOR.MINOR.PATCH`). The matching Git tag is `v0.1.0`. A build-time target, owned by `cmake/modules/core.cmake`, writes `engine/core/base/Version.h` into `core`'s generated include folder on every build, with the version, short commit, build kind and platform. Nothing else types a version by hand.

| Where | Shows |
|---|---|
| first log line | version, commit, build kind, platform |
| debug overlay | the same four |
| package manifest | the same four |

`engine.py package` fails if the manifest's version stamp is missing. This is a design rule, not protection: someone with the source can remove it.

## Not designed

- `ProjectDesc`, `Clock` and `OverlayContext`.
- `Engine`'s constructor, `Run` and error reporting.
- `Game` has `float dt`; the rules use `f32`.

## Key takeaways

- Member order is shutdown order; a game reads actions, never keys.
