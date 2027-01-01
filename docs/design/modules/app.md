---
title: "application: the loop, the project file and the bindings"
description: "Start-up, the frame loop, input, splash, game states, game UI and text, plus the modules project and bindings."
updatedAt: 2027-01-01
---

# application: the loop, the project file and the bindings

> **Context**: Start-up, the frame loop, input, splash, game states, game UI and text, plus the modules project and bindings. Up: [start here](../start-here.md).

Only [the core today](#the-core-today) is built; the rest is design. What each module may use is in [layout](../build/layout.md#who-may-depend-on-whom); shared limits are in [memory and limits](memory-and-limits.md).

## The core today

The engine core is what every game stands on: a window, a loop, input, drawing and a list of things in the world. A game is written against engine headers only, so what runs underneath can be replaced without changing the game. The application owns the loop, the window and renderer are interfaces, and each platform plugs in its own implementation.

### What goes where

| Part | Holds | Never holds | Today |
|---|---|---|---|
| Engine, `source/engine/` | the loop, world, input actions, window and renderer interfaces | a settings file name, a window size, anything one game needs | built |
| Runtime, `source/runtime/` | the program around a game: reads settings, opens the window and renderer, runs | game rules | built: `runtime::Run` |
| Editor, `source/editor/` | tools for making a game: panels, scene editing, saving | anything a shipped game needs | built: changes the running game, saves nothing ([editor](editor.md#the-editor)) |
| Game, `games/jetFighter` | rules, its own components, which keys mean what | library calls | Rime Run: flight, gate race, sortie, menus ([the jet game](../game/rime-run.md)) |

### The contract

| Header | What a game or an adapter relies on |
|---|---|
| `application/game.h` | `Game` (`Shaders`, `OnStart`, `OnUpdate`, `OnDrawOverlay`, `OnDrawHud`) and `GameContext` |
| `application/hud.h`, `modelLibrary.h` | `Hud` widgets; `ModelLibrary`, models by name and the name of a found model |
| `application/editorWindow.h`, `debugReport.h` | `EditorWindow`, the editor's hook; `DebugReport`, `DebugPointer` and `EditorRequests` (quit, text to copy, volume) |
| `application/inputActions.h` | named axes: an axis is a list of `ButtonPair`s, one key or mouse button per direction |
| `application/application.h` | `Application::Frame`, one turn of the loop |
| `platform/window.h`, `input.h` | the window interface, which can also set the clipboard; our own key and mouse button names |
| `platform/mainLoop.h` | the only thing that differs between Mac and web |
| `renderer/renderer.h` | boxes, meshes, images, text, rectangles, a game's shaders and the camera |
| `runtime/run.h` | `Run`; `ReadWindow` and `ReadMaxFrameSeconds`, which turn settings into a `platform::WindowDesc` and the longest frame step |

None of them names a library. `tests/application/applicationTest.cpp` runs the whole loop with a fake window and renderer.

### The loop

```text
runtime::Run           read settings, open the window and renderer
  Application          OnStart, once
    platform::RunMainLoop: while (Frame())   (web: the browser calls Frame each frame)
      window->PumpEvents()      false ends the loop
      Input.Read(window)        keys and mouse buttons into axes
      the editor may hold or change the seconds (pause, step)
      OnUpdate once, with the seconds since the last frame, capped by [time] maxFrameSeconds
      World.ApplyDeferred, Audio.Update
      renderer: draw a box or mesh per entity with a Transform and a Shape, then OnDrawOverlay and OnDrawHud
      editor only: the picture goes into a panel, then the editor draws itself
```

### Settings

[`config/engine.ini`](../../../config/engine.ini) holds every setting and `config/user.ini` overrides it. A missing or unreadable value gives the default, without a log line ([decision 118](core.md#decision-settings-are-read-with-inihs-inireader)). A key in `user.ini` that `engine.ini` does not have, such as one that moved, is logged as unknown. The title comes from the game.

| Setting | Meaning |
|---|---|
| `[window] width`, `height` | 1 to 16384 |
| `[window] fps` | most frames a second; 0, the default, adds no cap; the web build ignores it |
| `[window] vsync` | wait for the screen before showing a frame; on by default, so frames follow the screen |
| `[window] antiAliasing` | 4x MSAA; on by default; needs a restart |
| `[window] highDpi` | draw at the screen's pixel density; on by default; needs a restart; the web build ignores it |
| `[time] maxFrameSeconds` | longest step one frame may give the game; at least 0.001 |
| `[audio] volume` | 0 to 1 |
| `[log] file`, `fileMegabytes`, `fileCount` | log file and its rotation; an empty name writes none |
| `[logLevels] engine`, `base`, `game` | `trace`, `info`, `warn`, `error` or `critical` |

The editor's own settings are in [`config/editor.ini`](../../../config/editor.ini), with personal lines in `config/editorUser.ini`.

### Library messages

raylib prints through the engine's logger, on the `engine` channel. Its warnings and errors show by default; its start-up messages are `trace`, so `engine = trace` in `config/user.ini` shows them.

### Changing the library

Library code lives in `source/adapters/<library>/`, outside the engine ([decision 113](../build/layout.md#decision-code-over-a-library-lives-in-sourceadapters)). A new library means a new adapter folder, its target in `cmake/engine.cmake` which defines the engine's `Create` functions and `Inflate` ([decision 116](../build/layout.md#decision-the-runtime-and-games-call-only-the-engine-and-cmake-chooses-the-adapter)); updating raylib touches only its folder. Mac and web differences are in `desktop/` and `web/` folders.

### Who calls whom

![Start-up, in order](../../diagrams/flow-startup.svg)

![One frame, in order](../../diagrams/flow-frame.svg)

How the parts connect, and every class, are in [how the parts connect](../../architecture/how-it-connects.md). The pictures are [generated](#decision-diagrams-are-generated-by-one-python-script-and-checked-everywhere). `OnStart` runs once, after the window and renderer exist.

### What the engine logs about a run

A game writes nothing for these. The lines are on the `engine` channel.

| When | Line |
|---|---|
| the game has started | `game started`, with the load time, entity count and screen size |
| the window gains or loses focus | `window focus=` |
| the screen changes size | `screen resized` |
| the cursor is taken or freed | `cursor captured=` |
| a frame takes longer than `ReadMaxFrameSeconds` | `slow frame`, at most one a second |
| the application is destroyed | `game ended`, with seconds, frames, slow frames and peak memory |

The web never destroys the application, so it has no `game ended` line. What only the game knows, such as a gate passed, is not logged.

### Not built yet

| Piece | When |
|---|---|
| Events (resize, focus) | when something must react to one |
| Layers | when the editor needs more than its one hook |
| Rebinding from a file | with `game.json` |
| Physics | when the game needs it |

### What is ours and what a library does

Checked on 2026-12-29 against raylib 6.2.

| Part | raylib gives | Blackfrost |
|---|---|---|
| Window | opens it | wraps raylib behind `platform::Window` |
| Main loop | nothing; the program writes it | `platform::RunMainLoop`, because a browser calls the frame itself |
| Keys and mouse | current state of each | the same polling on `platform::Window`, with our own key names |
| Named actions | nothing | `InputActions`: one axis from keys and mouse buttons |
| Entities | nothing | our own small `world::World` ([decision](world.md#decision-our-own-small-component-storage)) |
| Start-up | nothing | the game has `main` and calls `runtime::Run` with its `Game` |
| Passing systems | global calls | `GameContext`, handed to each call |

Named actions are the only input piece we add. Passing systems in, not reaching for a global, is what lets the tests run the loop with a fake window.

### Decision: raylib under platform for now

> The folder and the switch below are replaced by [decision 113](../build/layout.md#decision-code-over-a-library-lives-in-sourceadapters) and [116](../build/layout.md#decision-the-runtime-and-games-call-only-the-engine-and-cmake-chooses-the-adapter).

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
    virtual void OnDestroy(GameContext&, world::EntityId) {}   // before an entity is removed
    virtual void OnStop(GameContext&) {}                       // once, when the game ends
    virtual void Save(reflect::Writer& out) const = 0;                                  // step 9
    virtual Result<void> Load(reflect::Reader& in, u32 version) = 0;                    // step 9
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
    std::unique_ptr<renderer::Renderer> Renderer;
    assets::AssetManager Assets;
    audio::Mixer Audio;
    physics::World2d Physics;
    base::TrackedResource SceneMemory;
    world::World World;              // World(SceneMemory)
    application::SceneLoader Scenes;
    Rng Random;
    bindings::Bindings Bindings;
    services::SaveStore Saves;            // step 9
    bindings::FrameData FrameData;       // its type is not designed yet
    Extent2 ScreenSize;
    bool IsRunning = false;
    std::unique_ptr<application::Game> Game;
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
    if (HostPlatform->Window().Pixels != ScreenSize) { ScreenSize = HostPlatform->Window().Pixels; Renderer->Resize(ScreenSize); }
    Input.Collect(*HostPlatform);
    if (OverlayLayer) { Input.Ignore(OverlayLayer->Claim(HostPlatform->Events())); }   // before the game sees input
    Commands.Drain(Context);                       // the only place edits happen
    const int steps = GameClock.StepsDue(now, 4);      // 0 when paused, 1 for a single step
    for (int n = IsRunning ? steps : 0; n > 0; --n) {
        World.KeepPreviousTransforms();
        Game->OnStep(Context, GameClock.Step());
        Bindings.CopyWorldToPhysics();                // what the game wrote goes in
        Physics.Step(GameClock.Step());
        Bindings.CopyPhysicsToWorld();
        Bindings.AdvanceAnimation(GameClock.Step());   // sprite clips
        for (EntityId entity : World.PendingDestroys()) { Game->OnDestroy(Context, entity); }
        World.ApplyDeferred();                        // DestroyLater
    }
    if (IsRunning && (steps > 0 || !GameClock.IsPaused())) { Game->OnFrame(Context, GameClock.FrameSeconds()); }
    World.UpdateTransforms();
    Bindings.Build(FrameData, GameClock.Blend());
    if (OverlayLayer) {
        OverlayLayer->Update(OverlayContext);      // builds panels, posts commands
        OverlayLayer->ContributeViews(FrameData.Views);   // may add views and draw lists
    }
    Renderer->Render(FrameData.Frame, FrameData.Views);
    Audio.Update();
    Assets.Pump();                                 // finished loads become visible
    Bindings.UploadAssets(Assets, *Renderer);      // and reach the renderer
    FrameArena.Reset();
}
```

The layer is the only hook for tools. `application` defines it and knows nothing of [the overlay](debug.md#turning-it-on), which implements it:

```cpp
namespace bfrost::application {

struct InputClaim { public: bool IsKeyboardClaimed = false; bool IsPointerClaimed = false; };

struct LayerContext {                      // reads are const; writes are commands
public:
    const world::World& World;
    const renderer::Renderer& Renderer; // FrameStats(), with passes and GPU bytes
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
    virtual InputClaim Claim(std::span<const platform::InputEvent> events) = 0;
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
    ActionId Find(std::string_view name) const;                 // invalid if game.json has none
    bool IsPressed(ActionId) const;                     // latched until one fixed step reads it
    bool IsReleased(ActionId) const;
    bool IsHeld(ActionId) const;
    f32 Axis(ActionId) const;                         // -1 to 1
};

class SceneLoader {
public:
    Ticket Load(std::string_view path);               // switches between frames
    std::optional<Result<void>> Take(Ticket);
};

struct GameContext {
public:
    world::World& World;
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

- A game reads **actions** (`jump`) and **axes** (`move`, -1 to 1), never keys. `game.json` maps them to keys and mouse buttons.
- `IsPressed` and `IsReleased` stay latched until one fixed step reads them; `IsHeld` is the current state.
- Order of claim: debug overlay, then game UI, then game actions.
- [Mouse and keyboard only](#decision-mouse-and-keyboard-only-for-now) for now.
- Recording stores action values per step, which is what replay tests use.
- Deferred: a rebinding screen (first release to players), text input with an input method editor (first game that asks for a name).

### Splash screen and version stamp

Every game built with Blackfrost and started by `runtime::Run` opens with the Blackfrost splash in `release` and `dist` builds. `debug` starts straight into the game ([decision](#decision-the-runtime-adds-the-splash-in-release-and-dist)). The splash shows no version number. It is one picture with a short sound ([decision](#decision-the-splash-is-one-picture)).

In a game it shows once, for 2.5 s, before the first game frame: the picture fades in from `#03060b`, holds and fades out.

#### Built today

`runtime::Run` wraps the game in a `Splash`, a `Game` that draws the picture and plays the sound once, then forwards `OnUpdate`, `OnDrawOverlay` and `OnDrawHud`. `OnStart` runs at once, so the game loads behind the splash, and the window still closes. One frame counts for at most 0.1 s, so a stall cannot skip it. The picture is scaled to fit any window and centred. The sound plays at `[audio] volume`; with no audio device it is skipped, and a browser may keep it silent until the player clicks or presses a key.

`cmake/scripts/embedImages.cmake` writes `splash.png` and `sound.wav` from `docs/design/assets/splash/` into the runtime library.

Not watched on a Mac or the web. The reduced motion form and a longer load holding the logo are not built. The packaging check is built for Mac.

#### It cannot be removed

- No setting, call or other build flag skips, shortens or replaces it in `release` or `dist`.
- It is added by `runtime::Run`. A program with its own `main` around `application::Application` shows none, so a game build must start with `runtime::Run`.
- `bfrostTool package`, which always builds `dist`, fails if the program lacks the splash marker (Mac only).
- Someone who has the engine's source can still edit it out. If the source is ever shared, the licence must require the splash.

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

Built: the header (by `cmake/scripts/version.cmake`) and the first log line of a game. A Mac package holds the same four in `manifest.ini`. A game shows none of it on screen; the editor's Statistics panel shows the version. The commit ends in `-dirty` when the build had uncommitted changes.

The version has one source: `project(bfrost VERSION 0.1.0 ...)` in the root `CMakeLists.txt`, with `0.1.0` as the first number; see [decision 155](../build/build-and-ship.md#decision-one-version-in-cmakeliststxt-semantic-from-0x). A build-time target, owned by `cmake/engine.cmake`, writes `base/version.h` into `base`'s generated include folder on every build, with the version, short commit, build kind and platform. Nothing else types a version by hand.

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

The only module that sees both `world` and the systems. It fills the `RenderFrame`, copies what the game wrote into physics and brings the results back, advances sprite clips and hands loaded assets to the renderer. Because of it, no system needs to know that the scene exists.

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
Bindings.CopyWorldToPhysics();
Bindings.CopyPhysicsToWorld();
Bindings.AdvanceAnimation(GameClock.Step());
Bindings.Build(FrameData, GameClock.Blend());
Bindings.UploadAssets(Assets, *Renderer);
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

Game one: game code using `renderer` sprites and text, placed by anchors (corner or centre plus offset), rectangle buttons reading input, focus moved by keys.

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

> The length is now 2.5 s ([the splash is one picture](#decision-the-splash-is-one-picture)).

- **What:** every game starts with the 5 second Blackfrost splash. No setting, API or build flag skips it, except a headless run.
- **Why:** every game built with the engine carries its name. The notes record no rejected option.
- **How:** the images and timing are compiled into the engine library, and the packaging step fails without the marker (designed, not built). The [text form](#built-today) is built.
- **Impact:** every game waits for it at start-up. If the source is ever shared, the licence must require it.

## Decision: the runtime adds the splash in release and dist

Supersedes: [every game shows the Blackfrost splash](#decision-every-game-shows-the-blackfrost-splash), for where it is drawn and when.

- **What:** the splash is a `Game` in `source/runtime/` that wraps the real one. `runtime::Run` adds it in `release` and `dist`, never in `debug`. `application::Application`, which runs the frame loop, stays in the engine. The runtime holds only start-up, settings and the splash.
- **Why:** you chose this on 2026-12-30: the engine does not draw a splash, and the runtime stays thin. Rejected: moving the loop to the runtime; removing the runtime; a splash in `Application`; a switch of its own.
- **How:** `AddSplash` asks the build kind (`IS_OPTIMIZED`).
- **Impact:** a program that builds its own `main` around `Application` shows no splash, so game builds must use the runtime's entry point.

## Decision: the splash is crisp and has a sound

- **What:** the emblem layers are 1024 px and the name is 2400 px wide, drawn with mipmaps. The splash plays a sound made in code.
- **Why:** you found the splash low quality and silent on 2026-12-30. Rejected: drawing shapes in the renderer, which needs new engine calls and retypes the lettering; a sound file, which would be a new asset.
- **How:** the layers are rendered from `blackfrost-splash.svg`; the name is the earlier image enlarged with hardened edges. `AddImage` builds mipmaps, which the web build may skip for the name.
- **Impact:** the splash textures use about 50 MB of video memory until the game ends. Above 2560 px wide the images are enlarged.

## Decision: the splash is one picture

Supersedes: [the splash is crisp and has a sound](#decision-the-splash-is-crisp-and-has-a-sound).

- **What:** `splash.png`, 16:9, fades in, holds and fades out in 2.5 s, with `sound.wav`.
- **Why:** you chose this on 2026-12-30: show a quick image and go away for now; an animated video comes later.
- **How:** `source/runtime/src/splash.cpp`. Replace the two files in `docs/design/assets/splash/` and build the engine again.
- **Impact:** no animation until the video is built.

## Decision: one update each drawn frame

> The step is now capped by `[time] maxFrameSeconds`, so "no upper bound" no longer holds.

- **What:** the engine calls `Game::OnUpdate(context, seconds)` once before drawing each frame, with the whole time since the last one. No fixed step and no upper bound. Replaces the fixed time steps below; the one seeded generator stays proposed. `OnStep` and `OnFrame` are gone.
- **Why:** you chose this on 2026-12-29: one call, nothing to tune. Rejected: 60 fixed steps with at most four a frame.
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

## Decision: diagrams are generated by one Python script and checked everywhere

Supersedes: diagrams of built code are generated.

- **What:** `tools/architecture.py` writes the class list and every diagram of built code as `.svg` and `.drawio`. `tools/rules.py` fails when they differ from the code.
- **Why:** the owner found the old pictures hard to read, and they were drawn only on a Mac with clang-uml and Graphviz, so CI could not tell when they were stale. Rejected: keeping clang-uml; drawing by hand.
- **How:** the standard library reads the headers and sources; `notes.json` and `pictures.json` in `docs/architecture/` hold what code cannot say.
- **Impact:** a new type needs a line in `notes.json`. The reader is a small parser, not a compiler, so unusual C++ can be missed. Call chains are no longer drawn from the code; the sequences are written and their names checked.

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

## Decision: mouse and keyboard only, for now

- **What:** games read the mouse and the keyboard. There is no gamepad support. Replaces the gamepad part of [input is named actions](#decision-input-is-named-actions-and-the-app-has-states).
- **Why:** you chose this on 2026-12-30, to keep only what is used.
- **How:** `platform::Button` holds keys and mouse buttons; an axis is a list of button pairs.
- **Impact:** named actions stay, so another device can be added behind them.

## Decision: text is UTF-8 and looked up by key

- **What:** player-facing text lives in one table per language, never in code.
- **Why:** adding a language must not touch code. Rejected: text in scenes and scripts.
- **How:** fonts are assets. Access: remapping, text size setting, captions for spoken lines, colour never the only signal.
- **Impact:** right-to-left and complex scripts are not designed.

## Built today: what a game is handed

`GameContext` holds the world, input, renderer, `Audio`, `Assets` (the pack), the camera and `Models`. A game returns its shaders from `Shaders()` and draws its HUD in `OnDrawHud`. The runtime opens the window, renderer, audio and asset pack and gives them to `Application` as one `Services` value.

## Decision: a game calls only the engine calls listed here

- **What:** a game includes `engine.h` and calls the engine only as the code and table below show. It names files and describes things; the engine loads, builds and draws them.
- **Why:** you agreed on 2026-12-30. `jetFighter.cpp` uploaded meshes itself, and view files built triangles, camera maths and HUD layout. Rejected: leaving the renderer, pack and camera open to games.
- **How:** one row at a time (task RV-15 in [open work](../../TODO.md)). Later decisions of the same day win over names here: mouse and keyboard only, one word per thing (`GameShaders`, not a second word for the look), and no renderer or library header of an adapter.
- **Impact:** until the last row is built, `GameContext` still has `Renderer`, `Audio`, `Assets` and `Camera`, and the splash draws through `Renderer`.

```cpp
struct GameContext {
public:
    world::World& World;
    InputActions& Input;
    ModelLibrary& Models;
    SoundPlayer& Sounds;
    Scenery& Land;
    CameraRig& Camera;
};

class Game {
public:
    virtual renderer::GameShaders Shaders() const;
    virtual void OnStart(GameContext& context) = 0;
    virtual void OnUpdate(GameContext& context, f32 seconds) = 0;
    virtual void OnDrawHud(Hud& hud);
};
```

| A game calls | It replaces | State |
|---|---|---|
| `ModelId jet = context.Models.Find("jet")` once, then `world::Shape{.Model = jet}`; `Shape::IsHidden` | reading the pack, `AddMesh`, hiding by a scale of 0 | built |
| `context.Models.Add(corners, tints)` for a shape the game builds in code | `Renderer.AddMesh` | built |
| `Font()` returns the name of a font in the pack | reading the pack, `Renderer.SetFont` | built |
| `SoundId crash = context.Sounds.Find("crash")`, `Play(crash)`, `Loop(engine, volume, pitch)` | sample generation in `sounds.cpp` | not built: needs sound files, which you have not approved |
| `context.Land.AddGround({halfSize, cell, height, colour})`, `AddWater({level, halfSize, colour})`, `AddScatter({model, place})` | `models.cpp` | not built: see the open question below |
| `context.Camera.Chase(entity, {distance, height, lookAhead, lean, turnEase})`, `Seat(entity, {ahead, up})`, `SetFieldOfView(degrees)`, `Snap()`, `Hold()` | `chaseCamera.cpp` | not built: the camera stays above the ground of the row before |
| `hud.Text(anchor, offset, size, text, colour)`, `Bar(anchor, offset, size, fraction, colour)`, `Rect(anchor, offset, size, colour)` | screen maths in `hud.cpp` | built |
| `Shaders()` returns the game's compiled shaders and their values | `Renderer.SetShaders` | built |

- **Names:** `Find` on a missing name logs once and returns an id that names nothing; a shape with such an id is drawn as a box.
- **Functions:** `height`, `colour` and `place` run while loading, never each frame. Ground is baked into meshes, so thousands of trees cost no entities.
- **Camera:** the engine moves it after `OnUpdate` and keeps it above the ground it built.
- **HUD units:** 36 rows of screen height. An offset runs from the anchor to the item's top left.
- **Where:** `ModelLibrary`, `SoundPlayer`, `CameraRig` and `Hud` live in `application`. Terrain building is a new `procedural` module.
- **Stays with the game:** flight, terrain height and colour, where trees stand, the numbers for the camera, what the HUD says, its shaders, the key bindings.
- **Open:** the flame and the trees are triangles built by the game. Do they become model files, or does the engine offer simple shapes, and what does `place` return (position, size, colour)?
- **Not covered:** menus, saves and levels from files.

## Decision: a game names its font and gives built shapes to the model library

- **What:** `Game::Font()` returns the name of a font in the game's pack, or nothing for the built-in one. A shape built in code goes to `ModelLibrary::Add`, which returns its `ModelId`.
- **Why:** you asked on 2026-12-30 that a game only says what to load and the engine loads and draws it. Rejected: the game handing font bytes and meshes to the renderer itself.
- **How:** `Application` loads the font once, before `OnStart`. `Add` refuses an empty shape and one whose corners and tints differ in number.
- **Impact:** the jet game no longer uses `Renderer` or `Assets`. Both stay in `GameContext` until the other rows are built.
