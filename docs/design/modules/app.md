---
title: "application: the loop, the project file and the bindings"
description: "Start-up, the frame loop, input, splash, game states, game UI and text, plus the modules project and bindings."
updatedAt: 2026-12-29
---

# application: the loop, the project file and the bindings

> **Context**: Start-up, the frame loop, input, splash, game states, game UI and text, plus the modules project and bindings. Up: [start here](../start-here.md).

Only [the core today](#the-core-today) is built; the rest is design. What each module may use is in [layout](../build/layout.md#who-may-depend-on-whom); shared limits are in [memory and limits](memory-and-limits.md).

## The core today

The engine core is what every game stands on: a window, a loop, input, drawing and a list of things in the world. A game is written against engine headers only, so what runs underneath can be replaced without changing the game. The shape follows [Hazel](https://github.com/TheCherno/Hazel) (the application owns the loop; the window and renderer are interfaces) and [O3DE](https://github.com/o3de/o3de) (each platform plugs in its own implementation).

### What goes where

| Part | Holds | Never holds | Today |
|---|---|---|---|
| Engine, `source/engine/` | the loop, world, input actions, window and renderer interfaces | a settings file name, a window size, anything one game needs | built |
| Runtime, `source/runtime/` | the program around a game: reads settings, opens the window and renderer, runs | game rules | built: `runtime::Run` |
| Editor, `source/editor/` | tools for making a game: panels, scene editing, saving | anything a shipped game needs | not built |
| Game, `samples/jetFighter` | rules, its own components, which keys mean what | library calls | a box jet |

### The contract

| Header | What a game or a backend relies on |
|---|---|
| `application/game.h` | `Game` (`OnStart`, `OnUpdate`) and `GameContext` |
| `application/inputActions.h` | named axes bound to key pairs, gamepad buttons and sticks |
| `application/application.h` | `Application::Frame`, one turn of the loop |
| `platform/window.h`, `input.h` | the window interface; our own key and gamepad names |
| `platform/mainLoop.h` | the only thing that differs between Mac and web |
| `renderer/renderer.h` | `BeginFrame`, `DrawBox`, `EndFrame` and the camera |

None of them names a library. `tests/application/applicationTest.cpp` runs the whole loop with a fake window and renderer.

### The loop

```text
runtime::Run           read settings, open the window and renderer
  Application          OnStart, once
    platform::RunMainLoop: while (Frame())   (web: the browser calls Frame each frame)
      window->PumpEvents()      false ends the loop
      Input.Read(window)        keys and gamepad into axes
      OnUpdate once, with the seconds since the last frame
      renderer: BeginFrame, DrawBox per entity with a Transform and a Shape, EndFrame
```

### Settings

Settings are read from `config/engine.ini`, and `config/user.ini` overrides it. A missing or bad value keeps the default and logs a warning. The title comes from the game.

```ini
[window]
width = 1280
height = 720
fps = 60        ; 0 draws as fast as it can; the web build ignores it
vsync = false

[input]
deadZone = 0.2  ; stick movement that is ignored, 0 to 1

[log]
file = logs/engine.log
fileMegabytes = 5
fileCount = 3
engine = info   ; also base and game
```

### Library messages

raylib prints through the engine's logger, on the `engine` channel. Its warnings and errors show by default; its start-up messages are `trace`, so `engine = trace` in `config/user.ini` shows them.

### Changing the library

Each module keeps library code in `src/backend/<name>/`, and `cmake/engine.cmake` picks it with `BFROST_BACKEND`. A new library means new `backend/` folders in `platform` and `renderer` and that one setting; updating raylib touches only those folders. Mac and web differences are in `desktop/` and `web/` folders, chosen the same way.

### Who calls whom

![Start-up, in order](../../diagrams/flow-startup.svg)

![One frame, in order](../../diagrams/flow-frame.svg)

![Call chain of the jet game](../../diagrams/core-calls.svg)

![How the types are linked](../../diagrams/core-classes.svg)

Every `make dev` (so also `run`, `test`, `check` and `all`) redraws them all when code has changed, with [clang-uml](https://github.com/bkryza/clang-uml) and Graphviz (`brew install clang-uml graphviz`), showing our own code only. Dashed lines are jumps a tool cannot see in the code: the frame callback and the virtual calls into the game. `OnStart` runs once, after the window and renderer exist.

### Not built yet

| Piece | When |
|---|---|
| Events (resize, focus) | when something must react to one |
| Layers | with the first overlay or the editor |
| Button actions (fire), rebinding from a file | when the game first shoots, and with `game.json` |
| Assets, audio, physics | iterations 3 to 5 |
| Escape as a game key: raylib closes the window on it | before a game binds it |

### What is ours and what a library does

Checked on 2026-12-29 against [Hazel](https://github.com/TheCherno/Hazel)'s `Application`, `Input`, `EntryPoint` and `LayerStack`, and raylib 6.2.

| Part | raylib gives | Hazel | Blackfrost |
|---|---|---|---|
| Window | opens it | wraps GLFW behind `Window` | wraps raylib behind `platform::Window` |
| Main loop | nothing; the program writes it | its own `while` in `Application::Run` | `platform::RunMainLoop`, because a browser calls the frame itself |
| Keys and gamepad | current state of each | `Input::IsKeyPressed`, polled, plus events to layers | the same polling on `platform::Window`, with our own key names |
| Named actions | nothing | nothing | `InputActions`: one axis from keys, gamepad buttons and sticks |
| Entities | nothing | the EnTT library | our own small `scene::World` ([decision](world.md#decision-our-own-small-component-storage)) |
| Start-up | nothing | the game supplies `CreateApplication`; the engine has `main` | the game has `main` and calls `runtime::Run` with its `Game` |
| Passing systems | global calls | global `Application::Get()` and static classes | `GameContext`, handed to each call |

Named actions are the only input piece we add beyond Hazel. Passing systems in, not reaching for a global, is what lets the tests run the loop with a fake window.

### Decision: raylib under platform for now

**Accepted** (2026-12-28). raylib 6.2 opens the window, reads input and draws, on Mac and web. Only the `src/backend/raylib/` folders of `platform` and `renderer` include it.

- **Why:** a game can run today, and the game code does not name the library, so it can be replaced piece by piece.
- **Instead of:** SDL3 and Dawn (WebGPU) for the first game. They stay the plan for when we own the renderer.
- **Cost:** raylib draws with OpenGL and WebGL, not WebGPU. The `platform` and `gpu` signatures agreed earlier the same day are not built.
- **To replace it:** add `src/backend/<name>/` to `platform` and `renderer`, and set `BFROST_BACKEND`.

## application: start-up, loop and shutdown

**The sketches below predate [decision 88](#decision-one-update-each-drawn-frame).** Where they show fixed steps, `OnStep` or `OnFrame`, the built loop calls `OnUpdate` once a frame.

`application` starts the engine, runs the frame loop and stops it in order. `application::Engine` owns every system, and your game is a `Game` object it calls. Start-up is a small state machine that never blocks, because a web page must not. The order of the members in `Engine` decides the order of shutdown. A game reads named actions, never keys.

| Item | Design |
|---|---|
| Responsibility | start-up, loop, shutdown, the game interface and input actions |
| Main types and ownership | `Engine` owns all systems by value or `unique_ptr` |
| Lifecycle | start-up states in [architecture](../../architecture.md#start-up); members destroyed bottom up |
| Errors | a lost device saves and reloads; any other start-up failure shows one message and stops |
| Threading | the loop and all game calls run on the main thread |
| Tests | a project outside the repository builds and runs on Mac and web; a replay gives the same state hash |
| Built at | [step 7](../plan/build-plan.md#steps-2-to-11); input actions at step 8 |

### Public headers

`application/`: `Engine`, `Module`, `Game`, `GameContext`, `InputActions`, with `Layer`, `InputClaim` and `LayerContext`. Signatures are below. Members of `Engine` are shown as a sketch.

### Where modules meet

Early, uncompiled sketches; [renderer design](renderer.md) and [engine ownership](#engine-ownership) win where they differ. Add an interface only for two implementations or a test double.

```cpp
class Module {                       // application; static library, no binary plugins
public:
    virtual ~Module() = default;
    virtual std::string_view Name() const = 0;
    virtual void RegisterTypes(reflect::TypeRegistry&) {}
    virtual void RegisterCommands(control::CommandRegistry&) {}
};
class Game : public Module {
public:
    virtual void OnStart(GameContext&) = 0;   // the few services a game may use
    virtual void OnUpdate(GameContext&, f32 seconds) = 0;   // once per drawn frame
    virtual void OnDestroy(GameContext&, scene::EntityId) {}   // before an entity is removed
    virtual void OnStop(GameContext&) {}                       // once, when the game ends
    virtual void Save(reflect::Writer& out) const = 0;                                  // step 9
    [[nodiscard]] virtual Result<void> Load(reflect::Reader& in, u32 version) = 0;      // step 9
};
std::unique_ptr<Game> CreateGame(const ProjectDesc&);   // the one symbol a game supplies
```

Registered types and commands must not capture the `Game` (no `this`): a command receives the current game when it runs, because `StopGame` replaces the object.

The other interfaces are defined once, where they are designed: [`Renderer`, `RenderFrame` and `RenderPath`](renderer.md#the-public-api), and [`Command`](editor.md#commands).

`AssetManager::Request<T>(AssetId)` returns a `Handle<T>` at once. Jobs have [no dependencies or barriers](core.md#ordering).

- Screenshot, play, pause and step need the renderer or frame loop, so `application` registers them.
- Queries and commands share one schema format. Scene commands address entities by saved ID; only an entity spawned during play, which has none, is named by its live `EntityId`.

### Engine ownership

`application::Engine` builds systems in dependency order and destroys them in reverse:

```cpp
struct Engine {                 // members are destroyed from the bottom up
public:
    std::unique_ptr<platform::Platform> HostPlatform;   // Platform::Create makes it
    ProjectDesc Project;
    jobs::Scheduler Jobs;
    std::vector<std::byte> FrameBytes;    // backs FrameArena; sized once
    Arena FrameArena;
    application::Clock GameClock;
    application::InputActions Input;
    base::Metrics EngineMetrics;
    base::ConsoleVariables Variables;
    reflect::TypeRegistry Types;          // filled once, from engine modules and the game
    control::CommandRegistry Registry;
    control::CommandQueue Commands;
    std::unique_ptr<gpu::Device> GpuDevice;
    std::unique_ptr<renderer::Renderer> SceneRenderer;
    assets::AssetManager Assets;
    audio::Mixer Audio;
    physics::World2d Physics;
    base::TrackedResource SceneMemory;
    scene::World SceneWorld;              // World(SceneMemory)
    application::SceneLoader Scenes;
    Rng Random;
    bindings::Bindings SceneBindings;
    services::SaveStore Saves;            // step 9
    bindings::FrameData FrameData;       // its type is not designed yet
    Extent2 ScreenSize;
    bool IsRunning = false;
    application::SplashState Splash;              // runs before StartGame
    std::unique_ptr<Game> ActiveGame;
    std::unique_ptr<application::Layer> OverlayLayer;   // optional overlay; last, so destroyed first
};
```

On the web, `main` puts `Engine` on the heap and never destroys it, so the browser's frame callback never outlives it.

Declaration order is shutdown order. With background work that is not enough: a job group's owner, such as `AssetManager`, cancels and waits for it in its destructor.

### The loop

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
        ActiveGame->OnStep(Context, GameClock.Step());
        SceneBindings.CopyWorldToPhysics();                // what the game wrote goes in
        Physics.Step(GameClock.Step());
        SceneBindings.CopyPhysicsToWorld();
        SceneBindings.AdvanceAnimation(GameClock.Step());   // sprite clips
        for (EntityId entity : SceneWorld.PendingDestroys()) { ActiveGame->OnDestroy(Context, entity); }
        SceneWorld.ApplyDeferred();                        // DestroyLater, AddLater
    }
    if (IsRunning && (steps > 0 || !GameClock.IsPaused())) { ActiveGame->OnFrame(Context, GameClock.FrameSeconds()); }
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

The layer is the only hook for tools. `application` defines it and knows nothing of [the overlay](debug.md#turning-it-on), which implements it:

```cpp
namespace bfrost::application {

struct InputClaim { public: bool IsKeyboardClaimed = false; bool IsPointerClaimed = false; };

struct LayerContext {                      // reads are const; writes are commands
public:
    const scene::World& SceneWorld;
    const renderer::Renderer& SceneRenderer; // FrameStats(), with passes and GPU bytes
    const base::Metrics& EngineMetrics;
    const Clock& GameClock;
    const base::ConsoleVariables& Variables;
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

}  // namespace bfrost::application
```

`ContributeViews` gets the game's screen view and may change the list: set `Overlays`, retarget a view offscreen, or add views with their own camera. Views draw in order, so a view showing another's picture comes after it and the screen view last. A layer making textures or targets takes a `renderer::Renderer&` at construction; the context stays read-only.

`Engine` creates the `Game` at startup and registers its types and commands once, so scenes load before anything runs. `StartGame()` sets `IsRunning` and calls `Game::OnStart`. `StopGame()` calls `Game::OnStop`, clears it and replaces the `Game` with a new one from `CreateGame`, without registering again. While `IsRunning` is false there are no fixed steps and no `OnFrame`, but the scene is still drawn. A player calls `StartGame()` once, after loading and after the [splash](#splash-screen-and-version-stamp) has finished.

`Engine::SetLayer(std::unique_ptr<application::Layer>)` hands over ownership. A layer's draw lists stay valid until the next `Update`.

Gameplay runs on fixed steps, drawing blends between the last two, and loads appear only at the end of a frame.

### Agreed for iteration 1

Agreed on 2026-12-28, then narrowed by [raylib under platform](#decision-raylib-under-platform-for-now). [The core today](#the-core-today) is what was built; the longer interfaces here and in [platform](platform.md#interface) and [gpu](gpu.md#interface) are what may follow.

What exists is in [the contract](#the-contract).

### GameContext

> **Not yet reviewed by the owner.** Added to fill a gap; not compiled.

The only services a game may use: references owned by `Engine`, valid for the run. No renderer, on purpose.

```cpp
namespace bfrost::application {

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
public:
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

}  // namespace bfrost::application
```

### Input

Code: `source/engine/application/src/input/`, from `platform` events. Step 8.

- A game reads **actions** (`jump`) and **axes** (`move`, -1 to 1), never keys. `game.json` maps them to keys, buttons, sticks and touch regions.
- `IsPressed` and `IsReleased` stay latched until one fixed step reads them; `IsHeld` is the current state.
- Order of claim: debug overlay, then game UI, then game actions.
- Gamepads are added and removed at run time; dead zone 0.2.
- Touch: up to 10 points, on-screen buttons as `ui` regions.
- Recording stores action values per step, which is what replay tests use.
- Deferred: a rebinding screen (first release to players), text input with an input method editor (first game that asks for a name).

### Splash screen and version stamp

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

#### It cannot be removed

- The splash images and timing are compiled into the engine library. They are not game assets.
- `Engine` runs it before the first game frame, except in [headless runs](#splash-state-and-checks). No setting, API, build flag or manifest key skips, shortens or replaces it.
- The packaging step fails if a shipped game lacks it (step 10).
- Someone who has the engine's source can still edit it out. If the source is ever shared, the licence must require the splash.

The game loads behind the splash; a longer load holds the logo and delays the fade. With reduced motion on (`WindowState::IsReducedMotion`), show the still logo for 2 s.

#### How it is drawn

The renderer only draws textured sprites with alpha blending, so the splash uses prepared images, one per moving part, in `assets/splash/`: `face`, `rim-0` to `rim-5`, `spike-left`, `spike-centre`, `spike-right`, `glow`, `wordmark` and `sweep-00` to `sweep-11`, all PNG. A build step decodes them and writes raw RGBA arrays into a `.cpp` file of the engine library. Movement is position, rotation, size and tint; there is no blur.

#### Splash state and checks

`Engine` holds a `SplashState` that ends before `StartGame()`. It is skipped only when the platform is headless, so smoke, replay and image tests reach the game; this exception is **not yet confirmed by the owner**. A test with a window asserts that the game's first update comes after the splash ends. From step 10, the packaging step scans a shipped program for the splash's marker symbol.

#### App icons

The files are in `assets/appIcons/`. The editor, tools and sample programs use the Blackfrost icon. A game supplies its own icon in its manifest; with none, the packager uses the Blackfrost one. Step 10.

| Target | Files |
|---|---|
| macOS app | `macos/blackfrost.icns` |
| Windows | `windows/blackfrost.ico` |
| Linux | `linux/`, 16 to 512 pixels |
| web | `web/`: favicon, touch icon, 192, 512 and maskable 512 |
| iOS | `ios/app-store-1024.png`, square and opaque |
| Android | `android/`: adaptive foreground and background, store icon |

#### Version stamp

The version has one source: `project(bfrost VERSION 0.1.0 ...)` in the root `CMakeLists.txt`, with `0.1.0` as the proposed first number (`MAJOR.MINOR.PATCH`). The matching Git tag is `v0.1.0`. A build-time target, owned by `cmake/engine.cmake`, writes `base/version.h` into `base`'s generated include folder on every build, with the version, short commit, build kind and platform. Nothing else types a version by hand.

| Where | Shows |
|---|---|
| first log line | version, commit, build kind, platform |
| debug overlay | the same four |
| package manifest | the same four |

the packaging step fails if the manifest's version stamp is missing. This is a design rule, not protection: someone with the source can remove it.

### Not designed

- `ProjectDesc`, `Clock` and `OverlayContext`.
- `Engine`'s constructor, `Run` and error reporting.

## project: reads `game.json`

`project` reads and checks `game.json`, the settings file of a game, and gives the result as a `Manifest`. A game may lower a limit there, never raise it. Only the job and the settings other modules expect are known so far.

| Item | Design |
|---|---|
| Responsibility | read and validate `game.json` |
| Main types and ownership | `Manifest` holds the settings |
| Lifecycle | read at start-up, before the start pack |
| Errors | a bad file returns a `Result` with file and line |
| Threading | not stated; start-up runs on the main thread |
| Tests | a project outside the repository builds and runs |
| Built at | [step 7](../plan/build-plan.md#steps-2-to-11) |

### Public headers

No signatures. Code: `source/engine/application/project/`.

### Not designed

- The `game.json` schema. Other notes expect: input actions and bindings, quality tier, budgets, lowered limits, `remote`, engine version.
- The `Manifest` declaration, and which `Engine` member holds it: the member list has none.

## bindings: joins the scene to the systems

The only module that sees both `scene` and the systems. It fills the `RenderFrame`, copies what the game wrote into physics and brings the results back, advances sprite clips and hands loaded assets to the renderer. Because of it, no system needs to know that the scene exists.

| Item | Design |
|---|---|
| Responsibility | copy data between the scene and renderer, physics, audio and animation |
| Main types and ownership | owns the map from asset handle to render handle and its source |
| Lifecycle | `Engine` member; destroyed before the world and the systems |
| Errors | not designed beyond the placeholder rule for missing assets |
| Threading | main thread only |
| Tests | covered by the step 7 sample; no unit tests listed |
| Built at | [step 7](../plan/build-plan.md#steps-2-to-11) |

### Public headers

No signatures. The calls used in [the loop](#the-loop):

```cpp
SceneBindings.CopyWorldToPhysics();
SceneBindings.CopyPhysicsToWorld();
SceneBindings.AdvanceAnimation(GameClock.Step());
SceneBindings.Build(FrameData, GameClock.Blend());
SceneBindings.UploadAssets(Assets, *SceneRenderer);
```

### Not designed

- `FrameData`, and the class declaration.
- How components map to sprites, bodies and sounds.
- How a generated mesh registers its rebuild function.

## Around the game

### Game states

Title, playing, pause and level change are game code (an `enum class` and a switch in `Game`; no engine state machine). A level change loads the next scene aside, shows the old one meanwhile and switches between frames; a per-level `AssetScope` releases old assets.

### Window and lifecycle

Resize and pixel-ratio changes call `Renderer::Resize` between frames. Fullscreen is an action. Hidden stops simulation and audio and saves ([input and lifecycle](#decision-input-is-named-actions-and-the-app-has-states)). On phones the system may kill a hidden app, so the autosave happens on hide, not on quit.

`[window] fps` and `vsync` pace the desktop build; on the web `requestAnimationFrame` drives the loop. Each frame gets the time since the last one ([decision 88](#decision-one-update-each-drawn-frame)).

### Game UI

Game one: game code using `renderer` sprites and text, placed by anchors (corner or centre plus offset), rectangle buttons reading input, focus moved by gamepad or keys.

Deferred: `systems/ui/` with [RmlUi](https://github.com/mikke89/RmlUi), when a game has more than about five menu screens. It needs a WebGPU renderer we would write; we do not write it for game one. **Default, not yet confirmed by the owner.** See [defaults](../decisions.md#defaults-for-open-technical-choices). Dear ImGui is never the player interface.

### Your own UI language

| Part | File or type |
|---|---|
| Parse, style, layout, bind, run | `parser.cpp`, `style.cpp`, `layout.cpp`, `binding.cpp`, `runtime.cpp` in `systems/ui/src/` |
| Code that games call | `ui::Document`, and `ui::Binder`, which reads properties through `reflect` |
| Import | `source/tools/assetBuilder/src/importers/ui/uiImporter.cpp`, with an asset type in `core/formats` |
| Preview and drawing | `source/editor/src/panels/uiPreview/`; renderer features `sprite` and `text` |
| Game files | `myGame/ui/` |

Do not write a language first: try [RmlUi](https://github.com/mikke89/RmlUi) (MIT, but you write its WebGPU renderer), which fits the same folders.

### Text and languages

Text is UTF-8 and [looked up by key](#decision-text-is-utf-8-and-looked-up-by-key): `strings/<language>.json` in the game, `strings/en.json` first. A missing key shows the key and logs once. The builder makes a font atlas from the characters the strings use. Step 5 draws left-to-right text only. Deferred: a second language (first release outside English), shaping for complex and right-to-left scripts (HarfBuzz, only with such a language), plural rules.

### Networking

**Stance: single player, no networking code.** Fixed steps, seeded random numbers, actions as input and state hashes are kept now, because adding them later is costly. A multiplayer game would start a `network` module with a server that decides; which model (lockstep or snapshots) is not chosen. A score table or purchase needs a server you control, outside the engine.

## Decision: every game shows the Blackfrost splash

- **What:** every game starts with the 5 second Blackfrost splash. No setting, API or build flag skips it, except a headless run.
- **Why:** every game built with the engine carries its name. The notes record no rejected option.
- **How:** the images and timing are compiled into the engine library, and the packaging step fails without the marker (designed, not built).
- **Impact:** every game waits for it at start-up. If the source is ever shared, the licence must require it.

## Decision: one update each drawn frame

- **What:** the engine calls `Game::OnUpdate(context, seconds)` once before drawing each frame, with the whole time since the last one. No fixed step and no upper bound. Replaces the fixed time steps below; the one seeded generator stays proposed. `OnStep` and `OnFrame` are gone.
- **Why:** you chose this on 2026-12-29, as [Hazel](https://github.com/TheCherno/Hazel) does it: one call, nothing to tune. Rejected: 60 fixed steps with at most four a frame.
- **How:** `Application::Frame` passes the elapsed seconds.
- **Impact:** after a stall or a hidden browser tab the next update gets one large time, so a fast thing can jump or pass through another. The same input no longer gives the same result, so replays need recorded frame times. Physics will want its own fixed step when it is built.

## Decision: fixed time steps and one seeded generator

- **What:** 60 simulation steps a second, counted as whole numbers, at most four a frame; one seeded random generator.
- **Why:** replays, tests and later multiplayer need identical results. Rejected: variable steps; standard library distributions, which may differ between compilers.
- **How:** generator state goes in the save; time beyond four steps is dropped, so the game slows rather than stalls.
- **Impact:** effects needing no replay may use their own generator.

## Decision: diagrams of built code are generated

- **What:** the pictures of code that exists are SVGs made from the code into `docs/diagrams/`. Designed, unbuilt parts have no picture yet.
- **Why:** you chose this on 2026-12-29: hand-drawn pictures went stale. Rejected: keeping 21 draw.io drawings of a design that is not built.
- **How:** `make dev` runs `.github/scripts/diagrams.py` with clang-uml and Graphviz when code changes.
- **Impact:** a diagram of a design still has to be drawn in draw.io ([DOC-08](../../../.claude/rules/documentation.md)).

## Decision: the engine's calls into a game start with On

- **What:** the engine calls `OnStart`, `OnStep`, `OnFrame`, `OnDestroy` and `OnStop`. `On` means the engine calls it; a plain verb such as `Create`, `Find` or `Load` means you call it. `OnDestroy` and `OnStop` do nothing unless a game writes them.
- **Why:** the name says who calls it and when. You chose this on 2026-12-28. Rejected: `Start`, `FixedUpdate` and `Update`, which look alike; `Init`, as there is no set-up-without-running moment.
- **How:** `OnDestroy` runs for each entity queued by `DestroyLater`, while its components can still be read. `Game` has no states of its own; a title or pause screen is an `enum class` in the game. `OnDestroy` and `OnStop` are built when the game first needs them.
- **Impact:** `World` needs a way to list queued destroys, designed with `application`.

## Decision: input is named actions, and the app has states

- **What:** games read actions such as `jump`, not keys; the app is running, hidden or lost.
- **Why:** keyboard, touch and gamepad must all work. Rejected: games reading SDL events.
- **How:** `game.json` maps actions to inputs; players may remap. Hidden stops simulation and audio, and returning clears the time debt. A lost graphics device saves and reloads. Sound starts after the first tap or key, as [browsers require](https://developer.mozilla.org/en-US/docs/Web/Media/Guides/Autoplay), on music, effects and interface buses with a mute.
- **Impact:** a title screen waits for one press.

## Decision: text is UTF-8 and looked up by key

- **What:** player-facing text lives in one table per language, never in code.
- **Why:** adding a language must not touch code. Rejected: text in scenes and scripts.
- **How:** fonts are assets. Access: remapping, text size setting, captions for spoken lines, colour never the only signal.
- **Impact:** right-to-left and complex scripts are not designed.
