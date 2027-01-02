---
title: "editor: commands, panels and agents"
description: "The command queue every outside edit goes through, the editor built on it, how it looks, and how agents drive it."
updatedAt: 2027-01-02
---

# editor: commands, panels and agents

> **Context**: The command queue every outside edit goes through, the editor built on it, how it looks, and how agents drive it. Up: [start here](../start-here.md).

The editor is not in the minimal engine; `control` is, from step 7. What each module may use is in [layout](../build/layout.md#who-may-depend-on-whom); shared limits are in [memory and limits](memory-and-limits.md).

## control: every outside edit

The editor, the overlay and agents never change the scene directly. Each change is a command on one queue, and the engine applies the queue between frames. Reading needs no command.

| Item | Design |
|---|---|
| Responsibility | one queue through which outside edits reach the scene; later queries, schema and undo |
| Main types and ownership | `CommandQueue` owns queued commands and later the undo history |
| Lifecycle | `Commands.Drain` is the first edit point of each frame |
| Errors | `CommandResult` with `Done`, `Pending` or `Failed`; past `MAX_QUEUED_COMMANDS` the request is refused |
| Threading | applied on the main thread; posting from another thread is not designed |
| Tests | not listed beyond the step 7 queue |
| Built at | queue at [step 7](../plan/build-plan.md#steps-2-to-11); undo and schema later |

### Public headers

`source/engine/application/control/`: `commands/`, `queries/`, `schema/`, `undo/`. `Command` and `CommandResult` are below. The undo rules are in [the editor design](#undo-and-redo).

### Commands

A command may finish now or later, so it returns a ticket.

```cpp
struct CommandResult {
public:
    enum class Status : u8 { Done, Pending, Failed };
    Status State = Status::Done;
    Value ResultValue;    // when done
    Error Failure;        // when failed
    Ticket PendingTicket; // when pending
};

class Command {
public:
    virtual ~Command() = default;
    virtual CommandResult Apply(CommandContext&) = 0;
    virtual void Undo(CommandContext&) {}
};
```

Moving an entity is `Done`. A screenshot is `Pending` until the GPU readback completes. Callers poll the ticket between frames.

### Not designed

- `CommandContext`, `CommandRegistry`, `Value`, `CommandQueue` and query signatures.
- Thread safety of posting, needed by `remote`.
- The access levels (read, mutate) as types.

## The editor

The editor is a program in `source/editor/` that runs the engine inside itself and draws its panels with Dear ImGui. Like everything outside the game, it reads directly and changes by command. It opens stopped: it runs the game for 30 updates so the game can load, then waits for Play. Stop brings back the scene you had before Play. Text is drawn at the screen's pixel density. It is built per game in the `debug` and `release` kinds.

An editor that pauses, steps, stops and changes the running game is built. It saves the entities you make in it ([decision](#decision-the-editor-saves-what-it-made-and-stop-starts-the-game-again)); the engine's scene files and `control` are not built. `make edit GAME=<name>` (Mac, debug build) opens the game running inside it (also tried on Linux on 2027-01-01). For how to use it, see the [editor guide](../../editor-guide.md).

| Part | Shows | Not built yet |
|---|---|---|
| Menu bar | File (open and save the scene, reload editor settings, save the layout to `config/editorLayout.ini`, forget it, copy the assets folder path, quit), Edit (undo, redo, settings, copy entity name, transform, mesh name), View (panels, toolbar, status bar), Run (play, pause, step, stop, build and package, game volume, log level for each channel), Entity (find, select next and previous, create a box, duplicate, show or hide, delete), Window (statistics, all panels, reset layout), Help (controls, about) | the guide: greyed |
| Toolbar | the design's tools; undo, redo, the four tools, World or Local, Snap, save, play, pause, step, stop, Editor camera and Reset layout work | |
| Hierarchy | every living entity by its `Name`, else `Entity <index>`, with an icon for mesh, box or neither, and whether it is hidden, which a click on the eye changes; search; eight or more `<stem> <number>` names fold into one group; a child sits under its parent, set by dragging a row ([decision](#decision-a-parent-is-a-component-the-editor-follows)) | changes |
| Properties | the name, then `Transform` and the mesh file name (`Box` or `Generated mesh` when it has none) and tint in closing sections. Name, position, rotation, scale, visibility and a box's tint change the running game; Add component adds a missing `Transform` or `Shape`; all of these can be undone | game components (they need `reflect`), removing a component |
| Game | the game, drawn into a texture at the panel's size, under a bar with frames a second, entities and draws; the selected entity's move, rotate or scale gizmo is drawn over the game ([decision](#decision-the-move-gizmo-is-imguizmo-over-the-game-view)) | |
| Scene | the world through the editor's own camera: look, fly, frame the selection, click to select, the gizmos ([decision](#decision-the-scene-tab-draws-the-world-with-the-editors-own-camera)) | grid, Lit and wireframe, drawing the game's camera and lights |
| Content browser | the game's `assetsSrc/` and `config/`: folder tree, breadcrumbs, back and forward, search, tiles named by file, read again every two seconds | thumbnails, import, drag into the scene |
| Text viewer | a double-clicked `.txt`, `.ini`, `.md` or `.json` file, read only; the first 256 KB, control characters removed, binary files refused | editing |
| Console | the newest lines with time, source and level; level filters with counts, search, clear | commands |
| Statistics | frame time and its graph, what a frame drew, peak memory, uptime and version | GPU time |
| Settings | Edit, Settings: the engine's and the editor's values, range-checked. Only values that differ are written, to `config/user.ini` and `config/editorChosen.ini` beside the editor; other lines are kept. Editor values apply on save, engine values at the next start. Layout presets: Default, Wide view, save current | the Code preset, key bindings, writing the project's `engine.ini` |
| Build and package | Run, Build and package screen: build and test, package for Mac and run the package with `bfrostTool`, started with a list of arguments and no shell, without stopping the frame; log with copy and stop. `bfrost edit` writes the project and tool paths to `config/editorProject.ini` | web package, step list |
| Code | errors and warnings in that log are listed with file and line; a double click, or File, Open project in my code editor, starts your own editor with a list of arguments and no shell. The program and arguments are read only from `config/editorUser.ini` and `config/editorChosen.ini`, never from the project's `editor.ini` | a code editor inside the editor |
| Projects screen | `./bfrost hub`, a small program with no game in it: the projects in `games/`, open one (`bfrost edit`), make one with `bfrostTool new`, or move one to the Trash with the `trash` command after typing its folder name; links, folders without `game.json` and anything not directly inside `games/` are refused, and no code path deletes files | recent projects, project templates, a folder picker |
| Status bar | running, paused or stopped, the selection, what is saved, the save, undo and pause keys | command search |

Changes to a component go through `application::Commands` and can be undone ([decision](#decision-an-edit-is-a-components-new-value)). Creating, duplicating and deleting an entity can be undone too ([decision](#decision-a-parent-is-a-component-the-editor-follows)). The game overwrites what it moves every frame, such as the jet. Only an entity made in the editor can be deleted, and no component can be removed: a game keeps the ids of its own entities and reads their components without checking.

Saving the layout writes `config/editorLayout.ini` beside the editor, read after `editor.ini` and `editorUser.ini`. It is a file of its own so that the next `edit`, which copies the repository's settings over the app's, keeps it. Forget saved layout removes it. Copy, Quit and the volume reach the engine as `application::EditorRequests`, because the engine owns the window and the sound device.

The design and every layout setting are in [how it looks](editor-look.md). Panels dock and resize; a drag lasts until the editor closes. The layout comes from [`config/editor.ini`](../../../config/editor.ini), with personal lines in `config/editorUser.ini` ([decision](#decision-editor-settings-have-their-own-file)). The font is Roboto Medium from Dear ImGui's repository (Apache License 2.0) with Font Awesome Free icons (SIL OFL 1.1), copied beside the editor, not shipped in a game.

`Q`, `W`, `E` and `R` choose select, move, rotate and scale, and `F` frames the selection ([decision](#decision-q-w-e-and-r-choose-the-tool-and-a-drag-writes-only-what-its-tool-changes)). `Cmd` (or `Ctrl`) with `.` pauses and resumes, with `Z` undoes, with `Shift` and `Z` redoes; the game gets no keys while the command key is held. A paused game is drawn but not updated, and Step runs one update of 1/60 s; its sounds are held until it runs again. A running game may overwrite an edit on its next update. `Cmd` with `S` saves the scene, and Stop starts the game again.

While a search box has focus the game gets no keys. The game still reads the mouse position of the whole window, not of its picture. All of its code is in `source/editor/`, the only code that includes Dear ImGui ([decision 150](#decision-the-editor-owns-dear-imgui)).

Keep the player interface (menus, health bar) apart: it is [game UI](app.md#game-ui), never ImGui.

**Designed, not built, from here to [How the editor looks](#how-the-editor-looks)**, except the choice of UI library and the theme file. Keys such as `Cmd+S`, play and stop, save, `control`, the camera tools and the panel code paths below do not exist yet.

### Screens

**Old design mockups, kept as history. They are not screenshots and not what is built.** For the editor as it is, see the [editor guide](../../editor-guide.md). Panels, sizes, colours and controls are in the [UI spec](#how-the-editor-looks).

**Edit.**

![Editor in edit mode](../assets/editor/editor-edit.png)

**Play.** The Game view takes input; the inspector stays live and marks what you changed.

![Editor playing the game, with live values](../assets/editor/editor-play.png)

**Camera selected, light theme.**

![Camera settings and dead zone in the light theme](../assets/editor/editor-light.png)

### UI library

| Option | For | Against | Verdict |
|---|---|---|---|
| **Dear ImGui** with [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo) | MIT; same renderer on web and Mac; panels in days; already used by the overlay | plain look; weak text layout | **chosen** |
| Qt | mature widgets, native feel | large; licence conditions; no useful web build | rejected |
| Web page editor | rich interface | a second code base and a protocol | rejected |
| RmlUi | HTML-like styling | built for game menus; we would write docking and trees | rejected for tools |

The layout uses docking ([decision](#decision-the-editor-docks-its-panels)). [Step 7 already pins](debug.md#where-the-code-sits) the `docking` branch for the overlay, and the editor shares it. Which release is not yet checked. The editor hosts the overlay's panels through `debug`'s public headers.

### Making it ours

One theme file sets every colour and size; panels never set their own. It is `source/editor/src/imgui/theme.cpp` ([decision](#decision-the-editor-owns-dear-imgui)).

Limits of ImGui to accept: no screen-reader support, weak complex-script text, little animation, and no system menu bar or hidden title bar without [platform code](#feels-native). If any becomes a need, revisit the library. The **player's** interface is separate and never ImGui: see [Game UI](app.md#game-ui).

### Window layout

A toolbar over four resizable rounded tiles: hierarchy left, viewport with `Scene` and `Game` in the middle, inspector right, assets or console below. `Scene` uses the editor camera; `Game` uses the game's camera. Sizes are saved per user, outside the project: [UI spec](#layout).

### Panels

| Panel | Job | Data source | Changes through | Code |
|---|---|---|---|---|
| Toolbar | play controls, save, gizmo mode | editor state, `application::Clock` | `play.*`, `scene.save` | `source/editor/src/shell/` |
| Hierarchy | entities as a tree; select, rename, reparent, delete | `world::World` | `entity.create`, `entity.destroy`, `entity.parent` | `source/editor/src/panels/hierarchy/` |
| Viewport | see and pick; move with gizmos | renderer offscreen target; pick pass of the editor render path | `entity.set` | `source/editor/src/viewport/`, `gizmos/` |
| Inspector | edit components of the selection | `reflect` type descriptions | `entity.set`, `component.add`, `component.remove` | shared, `application/debug` |
| Assets | browse sources, import, drag into the scene | `assetsSrc/`, `.meta` files, builder reports | `asset.import`, `entity.create` | `source/editor/src/panels/assets/`, `import/` |
| Console | log and typed commands | log ring, command registry | any command | shared |
| Profiler, Memory, Variables (later; the overlay shows them now) | as in the overlay | as in the overlay | `var.set` | shared |

The inspector builds widgets from the type description: number, checkbox, enum list, vector, colour, asset slot. A new component needs no editor code.

### Shortcuts and unsaved changes

| Keys (`Cmd` on Mac, `Ctrl` elsewhere) | Does |
|---|---|
| `Cmd+S`, `Cmd+Z`, `Shift+Cmd+Z` | save, undo, redo |
| `Cmd+D`, `Delete` | duplicate, delete selection |
| `W`, `E`, `R`, `F` | move, rotate, scale, frame selection |
| `Cmd+P`, `Cmd+.` | play or stop, pause |

Closing the editor or opening another scene with unsaved changes asks: Save, Discard or Cancel.

### Talking to the engine

- **Reads** are `const` calls on the main thread while nothing else writes.
- **Writes** are commands, always. A panel never holds a `World&` it can write through.
- A slow command returns a ticket ([commands](#commands)), and the toolbar shows it.
- There is no editor protocol: it is one process. Agents use `application/remote` into the same queue, so every editor action can be scripted.
- Commands name a saved entity by `PersistentId`, so history survives a reload. One spawned while playing has none, so it is named by its live `EntityId`, checked by generation. A live name is never stored, and play edits are not in history.
- Every entity made in the editor while stopped gets a `PersistentId` at creation.

### Views

The editor is an [`application::Layer`](app.md#the-loop). Before Play the game exists but is not running, so the scene loads and draws with no steps. In `ContributeViews` it:

1. points the game's view at its **Game** target;
2. adds a **Scene** view with the editor camera and its own target;
3. adds the screen view last, holding only the ImGui draw lists, which show both targets through `ColourOf`.

A hidden tab's view is left out. That is at most three of the [`MAX_VIEWS`](memory-and-limits.md#the-limits-table) four.

### Camera and camera events

The camera is a [game component](world.md#camera-tiles-and-sprite-animation), so the Inspector edits it like any other, and the Scene view draws its frame and dead zone. **Later, proposed:**

| Need | Design |
|---|---|
| See it | the Scene view draws the camera frame, dead zone and bounds; dragging an edge posts `entity.set` |
| More fields | zoom, follow smoothing, shake falloff |
| Events | game code and the editor use the same commands: `camera.shake`, `camera.zoom`, `camera.follow` |
| Timeline | a panel listing the last events by fixed step, read from a small ring in the game component; it records, it does not author cutscenes |

Cutscene authoring (keyframes on a timeline) is deferred until a game needs it.

### Materials and lights

Not part of game one. It arrives with [3D stage 2](../plan/goals-and-graphics.md#what-comes-later-for-3d): a Material tab over `MaterialDesc` (base colour, metallic, roughness, then textures), sun direction and intensity, and a view switch for lit, base colour, normals and roughness. Values apply on the next frame. A node-graph material editor is not planned.

### Play, pause and stop

| Button | What happens |
|---|---|
| Play | serialise the edit scene to memory, call `StartGame()`, start fixed steps from the saved seed |
| Pause | clock stops; inspector and hierarchy stay live |
| Step | one fixed step |
| Stop | call `StopGame()`, reload the serialised scene, restore the selection by its `PersistentId`; clear it if the entity was made during play |

- Edits made while playing are **discarded** at Stop. The inspector says so beside changed values, and the viewport gets a green frame.
- To keep a value, copy the component while paused and paste it after Stop.
- Save is disabled while playing, so a mid-game state never reaches the scene file.
- A crash in game code takes the editor with it. So the editor writes the edit scene to a recovery file before Play and every two minutes while it has unsaved changes.

### Undo and redo

| Rule | Detail |
|---|---|
| Unit | one user action: a whole gizmo drag or typed value is one entry |
| Stores | the command, with old and new values, and serialised entities for a delete |
| Size | 256 entries or 16 MB, oldest dropped |
| Scope | the open scene; cleared on scene change |
| Play mode | edits are not recorded |
| Dirty mark | `*` when the history position differs from the last save |
| Not undoable | import, build, save, package; each says so |

`control/src/undo/` owns the history, so an agent has the same undo.

### Build order

Each phase is useful alone, and none starts before hand-editing scenes slows you.

| Phase | Adds | Needs |
|---|---|---|
| 1 | panels, read-only hierarchy and inspector, console | the overlay (step 7) |
| 2 | editing with undo, theme | commands |
| 3 | viewport picking, gizmos, save | Scene view |
| 4 | play, pause, step, stop, live values | scene serialiser |
| 5 | camera frame and dead zone | camera component (step 8) |
| 6 | asset browser and import | builder |
| later | camera events, profiler tab, tile painting, materials and lights | a game that needs them |

## How the editor looks

**Stale: an earlier design, replaced by [the current one](editor-look.md).** Approved on 2026-12-27. The layout, colours and sizes below are replaced by [docked panels](#decision-the-editor-docks-its-panels); what that decision does not cover is not built.

One window: hierarchy left, viewport centre, inspector right, assets and console below. Each panel is a compact rounded tile, the dark theme is **Graphite**, and colour is only for the game, Play, Stop and the axes. Open [editor-screens.html](../assets/editor/editor-screens.html) to drag the gaps and press Play. It has only today's features. An AI UI/UX reviewer saw the earlier square version, not this one.

### Only what the first game needs

| In | Later, when a game needs it |
|---|---|
| Hierarchy, Scene and Game views, move, rotate, scale | materials and lights (3D) |
| Inspector: transform, sprite, body, camera | camera event timeline |
| Assets (sprites, tiles, sound), console | profiler tab (the [overlay](debug.md) already shows it) |
| Play, pause, step, stop, undo, redo, save | preferences window, layout presets, theme files, tile painting |

### Layout

```text
 (o)(o)(o) cave*  Save  Undo Redo      Play Pause Step Stop          toolbar, 40
 (Hierarchy   ) (Scene|Game                        ) (Inspector   )
 (+Add  search) (Move Rotate Scale   zoom grid snap) (name        )
 (cave.scene  ) (             viewport             ) (v Transform )
 (  Player    ) (Assets|Console (1)                ) (v Movement  )
 (            ) (+Import | folders | files         ) (Add component)
```

| Panel | Default | Smallest | Largest |
|---|---|---|---|
| Hierarchy, width | 212 px | 180 | 420 |
| Inspector, width | 272 px | 260 | 480 |
| Assets and console, height | 184 px | 140 | 460 |
| Viewport | takes the rest | | |

- The 6 px gap between tiles resizes them; double click restores the default, arrow keys move it 16 px.
- Sizes are saved per user. Smallest window: 1280 by 720.
- **Game** shows only what the camera sees, letterboxed to the chosen aspect. **Scene** shows the grid, the faint camera box and the gizmo.

### Feels native

| Point | macOS | Linux |
|---|---|---|
| Title bar | hidden; the toolbar holds the window buttons and the scene name | system title bar, toolbar below it |
| Menu | the system menu bar (File, Edit, View, Window) | a menu button in the toolbar |
| Font | Inter and one icon font, shipped with the editor | same |
| Keys | `Cmd` | `Ctrl` |
| Theme | follows the system light or dark setting | same |

Dear ImGui gives neither the system menu bar nor a hidden title bar; both need a small platform file. The mockup uses the system font and its own drawn icons, and draws no menu. None of this is tried.

### Colour tokens

| Token | Dark (Graphite) | Light | Used for |
|---|---|---|---|
| `gap` | `#161618` | `#c8c8c8` | window behind the tiles |
| `panel` | `#242427` | `#f5f5f5` | tile |
| `field`, `edge` | `#1a1a1d`, `#3b3b40` | `#ffffff`, `#c4c4c4` | inputs, segmented controls |
| `line` | `#333337` | `#d6d6d6` | tile outline, section rule |
| `raise`, `pick` | `#343438`, `#424248` | `#e2e2e2`, `#dcdcdc` | button; selected row and tab |
| `on`, `on-text` | `#ececee`, `#161618` | `#262626`, `#ffffff` | active tool and toggle |
| `text`, `dim`, `off` | `#ececee`, `#9f9fa6`, `#777777` | `#1a1a1a`, `#555555`, `#888888` | values; labels; disabled |
| `play`, `stop` | `#4cc26a`, `#ee6a60` | `#1b742d`, `#b52d25` | transport; play frame |
| `axis-x`, `axis-y` | `#8f4744`, `#4f7343` | same | axis tags |
| `gizmo-x`, `gizmo-y` | `#ff5b50`, `#6ddb6d` | same | gizmo arrows |
| `changed` | `#22332a` | `#d5ecd9` | row changed while playing |
| `tile` | `#1a1a1d` | `#2b2b2b` | ground behind an asset picture |

`text` and `dim` on `panel` pass 4.5:1 in both themes. `off` is for disabled controls only. Other pairs are not checked.

### Sizes and text

| Item | Value |
|---|---|
| Text; small text | 12 px; 11 px (asset names) |
| Row in a list; inspector row; field | 24, 26, 22 px |
| Toolbar, tab strip | 40, 34 px |
| Corner radius | 12 px tile; 9 px viewport and segmented control; 7 px button, tab, row, field |
| Gap between tiles | 6 px |

- Sentence case, plain words: `Run speed`, not `runSpeed`. Units sit in the field: `7.5 m/s`, `0.0°`.
- A button is a verb, and an action keeps one name everywhere.
- Errors say what failed and what to do: "Import failed: door.png is larger than 4096 px. Resize it."
- No shadows, blur or gradients.

### Controls

| Control | Rules and states |
|---|---|
| Transport | Pause, Step and Stop use `off` until playing; while playing the viewport gets a `play` frame |
| Tool and toggle | the active one is inverted (`on`), unlike a selected row or tab (`pick`) |
| Hierarchy row | icon and name, 14 px indent; the scene is the root |
| Inspector section | one per component, a rule and title with a `...` menu |
| Field | drag a number to scrub, double click to type; changed while playing shows a tinted row and dot, with "Reverts on Stop" and Copy under the section |
| Asset tile | picture on a neutral ground, then name; drag into the scene |
| Console tab | badge counts warnings; there is no status bar |
| Empty states | say what to do: "Click an entity to see it here." |

### Built in Dear ImGui

Checked against the [`v1.93.1-docking`](https://github.com/ocornut/imgui/tree/v1.93.1-docking) release line's header (read from the `docking` branch). **Not built or run.**

**Tiles.** Each frame the editor works out five rectangles from the window size and three saved numbers, `left`, `right` and `bottom`. With `W` by `H` the window, `g` = 6 and `T` = 40 (toolbar):

| Tile | x | y | width | height |
|---|---|---|---|---|
| Hierarchy | g | T | left | H - T - g |
| Viewport | left + 2g | T | W - left - right - 4g | H - T - bottom - 2g |
| Inspector | W - right - g | T | right | H - T - g |
| Assets, console | left + 2g | H - bottom - g | as viewport | bottom |

One root window without title bar or padding holds them. Each tile is `SetCursorPos` then `BeginChild(id, size, ImGuiChildFlags_AlwaysUseWindowPadding)`, with `ChildRounding` 12 and a `line` outline drawn by us.

| Part | How in ImGui | Limit to accept |
|---|---|---|
| Resizing | an `InvisibleButton` over each gap, `SetMouseCursor` `ResizeEW` or `ResizeNS`, clamp to the limits | `ImGuiChildFlags_ResizeX` only drags a right edge, so it cannot serve the inspector or bottom tile |
| Saved sizes | three numbers in a small file of ours in the user's settings folder | set `io.IniFilename` to that folder too; the default writes to the working directory |
| Pill tabs, segmented controls | our own buttons with `FrameRounding` 7 on a rounded rectangle | `TabRounding` rounds only the top corners, so `BeginTabBar` is not used |
| Viewport picture | `AddImageRounded` with the game's texture, radius 9 | overlays and gizmos draw inside a rectangle |
| Rows inside a tile | inset 5 px, `FrameRounding` 7 | content clips to a rectangle, so it must stay clear of the rounded corners |
| Hierarchy, inspector | `TreeNodeEx`, two-column tables, `DragFloat`; `ImGuiListClipper` for long lists | |
| Text and icons | Inter plus an icon font; `style.FontScaleDpi` for the display | |
| Theme | `ImGuiStyle` set once from the tokens, in `source/editor/src/imgui/theme.cpp` | |
| Toolbar in the macOS title bar, system menu | a small Cocoa file and an SDL drag area | `BeginMainMenuBar` draws ImGui's own menu, not the system one |

Panels cannot be torn off or rearranged. Add docking only if that is missed.

**Prove first**, in a throwaway window before any panel: rounded tiles with draggable gaps, the rounded game picture, and the title bar on macOS.

### Done means

- The screens match the mockup at 1440 by 900 in dark and light.
- Every gap drags, stops at its limits and survives a restart.
- Nothing is cut off at 1280 by 720.

## Agents and MCP

CMake presets and CTest are the main agent interface and come first. State tests run without graphics (CI machines may have none); screenshots may need a software graphics driver.

An agent needs text scenes with a published schema, stable IDs, seeded generation, errors with file and line, a windowless run, screenshots, state dumps and input replay.

Every editor action is a command in `application/control`, so agents never need the editor. The MCP (Model Context Protocol) server is an adapter on top.

A browser page cannot accept connections, so a web game connects out to the server. The server listens on the local address only, wants a token for each run, checks the request origin and starts read-only. `application` does not depend on `remote`; the Blackfrost runtime or editor `main` attaches it. The packaging step fails if a release binary contains it.

Agent play in release is an option, `bfrost_add_game(... REMOTE_IN_RELEASE)`, with a compiled-in allow-list. It is designed, and not built until a game needs it.

### Where each part goes

AI-native: an agent can do and check everything ([list](#agents-and-mcp)). MCP is only the adapter on top.

| Need | Where |
|---|---|
| Type descriptions | `core/reflect/` |
| Commands, queries, schema | `commandRegistry.cpp`, `commandQueue.cpp`, `queries.cpp`, `schema.cpp` in `application/control/` |
| Local server and token | `application/remote/` |
| Server for agents | `source/tools/mcp_server/`; fixed project tools (build, test, run, package) plus the running game's registry |
| Editor-only commands | `source/editor/src/commands/register.cpp` |
| A game's own commands | `Game::RegisterCommands` |
| Turning it on for a game | `"remote": "develop"` in `game.json`, plus an allow-list in `application/remote` |

Each command has a name, typed arguments and an access level, read or mutate.

## Decision: the editor edits the world directly until control is built

> Replaced by [decision 154](#decision-an-edit-is-a-components-new-value): component edits go through `application::Commands` with undo.

Confirm: the owner has not agreed this.

- **What:** the properties, hierarchy and Entity menu write into the `World` between frames. Nothing is saved or undone.
- **Why:** the owner asked for what the engine already supports to be usable in the editor, and `control` is not built. Rejected: deleting the game's entities or removing components, which leaves a game reading a null component.
- **How:** edits happen in `EditorWindow::Draw`, outside any world loop. They move to commands when `control` is built, as [commands and type descriptions sit below the editor](#decision-commands-and-type-descriptions-sit-below-the-editor) says.
- **Impact:** a game may overwrite an edit on its next update.

## Decision: the editor runs the game in its own process

- **What:** one process links engine, game and editor.
- **Why:** live inspection with no protocol, and it works on the web. Rejected: a separate game process, which survives game crashes but needs a protocol, shared textures and two builds to match.
- **How:** commands and `const` reads; recovery file for crashes.
- **Impact:** a game crash closes the editor. Reopen this if that happens often.

## Decision: the editor replaces the runtime when a game is linked

- **What:** a game's build links `mainModule.cpp` twice: with `bfrost::runtime` for the game, and with `bfrost::editor` for `<name>Editor`. Both libraries define `bfrost::runtime::Run`. The engine draws the editor through `application::EditorWindow`.
- **Why:** no game changes, and no editor code in the runtime or a dist build. Rejected: a second main file in every game; an editor switch inside the runtime, which would ship with games.
- **How:** `bfrost::editor` is listed before the runtime on the link line, so the runtime's `Run` is not taken from its library. It is not built in dist.
- **Impact:** a game must call `bfrost::runtime::Run` from `mainModule.cpp`.

## Decision: play restores a snapshot

- **What:** Stop reloads the scene captured at Play.
- **Why:** it reuses scene save and load, with one world. Rejected: a second copy of the world, which needs every system to copy itself; keeping play edits, which saves half-simulated state.
- **How:** the serialiser used for files, into memory.
- **Impact:** every component must round-trip, which step 6 already tests.

## Decision: the editor is built with Dear ImGui

- **What:** the editor uses Dear ImGui, the library the debug overlay already uses.
- **Why:** one renderer on web and Mac, and panels in days. Rejected: Qt, which is large, has licence conditions and no useful web build; a web page editor, which is a second code base and a protocol; RmlUi, which is built for game menus.
- **How:** one theme file sets every colour and size. The player's interface never uses ImGui.
- **Impact:** no screen-reader support, weak complex-script text and a plain look.

## Decision: commands and type descriptions sit below the editor

- **What:** `core/reflect` describes types, and `application/control` runs commands.
- **Why:** scenes, inspector, undo, scripting and agents all need both. Rejected: commands inside the editor, because agents would have to link it.
- **How:** the editor, command line and agent server are clients.
- **Impact:** both must exist before scenes or the editor.

## Decision: the editor docks its panels

- **What:** a menu bar over Dear ImGui docked panels: hierarchy above properties on the left, the viewport, and the content browser and log as tabs under it. Near-black with an orange accent. Replaces the fixed rounded tiles of [how the editor looks](#how-the-editor-looks).
- **Why:** you asked for panels that resize and a dense tool-like look. Rejected: our own tiles with drag handles, which is code that docking already is.
- **How:** `DockBuilder` lays out the panels once at start from `config/editor.ini`. Dear ImGui writes no file.
- **Impact:** the editor uses one call set from Dear ImGui's internal header, which an upgrade may change.

## Decision: editor settings have their own file

- **What:** `config/editor.ini` holds what only the editor reads, and `config/editorUser.ini`, not in Git, overrides it.
- **Why:** you want engine settings and editor settings apart. Rejected: an `[editor]` section in `engine.ini`, which every game package carries.
- **How:** `make edit` copies both beside the editor. They are never in a game package. `uiScale` and `theme` stay in `engine.ini`, since the debug window reads them too.
- **Impact:** a changed value shows the next time the editor starts.

## Decision: the editor's layout is set in editor.ini

- **What:** which area each panel is in, its tab order, whether it starts open, the splits, bar heights, row sizes, gap, scale, font size and shadows are keys in `config/editor.ini` ([how it looks](editor-look.md#layout)).
- **Why:** you asked on 2026-12-31 for the whole layout to be configured by the `.ini`. Rejected: constants in the panels, and Dear ImGui's own saved layout file.
- **How:** `ReadEditorSettings` range-checks each value and `DockBuilder` builds from them.
- **Impact:** a drag still lasts only until the editor closes.

## Decision: the editor owns Dear ImGui

Built. Replaces where [one Dear ImGui layer](debug.md#decision-one-dear-imgui-layer-with-each-screen-drawn-on-top) lives, the editor's theme and layer there; the `Create` part of [the editor replaces the runtime](#decision-the-editor-replaces-the-runtime-when-a-game-is-linked); and `theme` and `uiScale` for the editor in [editor settings have their own file](#decision-editor-settings-have-their-own-file).

- **What:** the editor's theme, font, panels, layout and Dear ImGui host are in `source/editor/`. The engine gives it data (the world, frame figures, log lines, input) and the game drawn into a texture (`SetPicture`, `EndPicture`, `DrawTriangles`). No engine header holds an editor setting, theme or panel.
- **Why:** you said on 2026-12-31 that the editor should have complete control of Dear ImGui, which is used for only that small set of things. Rejected: an adapter that draws the editor, which puts the editor's look outside the editor.
- **How:** `application::EditorWindow` stays as a plain hook with `PictureSize`, `IsTyping` and `Draw`; `Create` and `Selected` leave it, and `source/editor/` constructs its own class. `EditorSettings` and `OutlineOf` leave the engine. The editor's theme and scale are read from `config/editor.ini`. `tools/rules.py` allows the Dear ImGui include in `source/editor/`.
- **Impact:** the move below, with no change to what you see. The debug window is [decision 151](#decision-the-debug-window-moves-into-the-editor).

| Was | Now |
|---|---|
| `source/adapters/imgui/src/editorWindow.cpp` | `source/editor/src/editorWindow.cpp` |
| `source/adapters/imgui/src/hierarchy.{h,cpp}`, `properties.{h,cpp}` | `source/editor/src/panels/` |
| `source/adapters/imgui/src/bottomPanels.{h,cpp}` | `source/editor/src/panels/contentBrowser.{h,cpp}` and `logPanel.{h,cpp}` |
| `source/adapters/imgui/src/host.{h,cpp}`, `theme.{h,cpp}` | `source/editor/src/imgui/` |
| `source/engine/application/include/application/outline.h` | `source/editor/src/outline.h`, beside `outline.cpp` |
| `EditorSettings`, `ReadEditorSettings` in `application/editorWindow.h` | `source/editor/src/settings.h` |
| `tests/imgui/imguiWindowTest.cpp` (editor cases), `tests/editor/` | `tests/editor/` |
| `bfrost_editor` in `cmake/engine.cmake`, listing adapter files | the files under `source/editor/` only |

## Decision: the debug window moves into the editor

Accepted on 2026-12-31 and built. Replaces [a Dear ImGui debug window](debug.md#decision-a-dear-imgui-debug-window-in-debug-and-release-builds).

- **What:** the performance window becomes an editor panel. A game run outside the editor shows no window. The engine and the runtime then hold no Dear ImGui.
- **Why:** it is the last reason for Dear ImGui outside the editor. Rejected: keeping it, which keeps `source/adapters/imgui/`, a second theme and `[tools]` in `engine.ini`.
- **How:** delete `application::DebugWindow`, `DebugStyle` and `DebugTheme`, `source/runtime/src/debugWindow*`, `source/adapters/imgui/` and `[tools]`; `debugPanel` moves to `source/editor/src/panels/`. `DebugReport` stays as engine data.
- **Impact:** `make run GAME=<name> CONFIG=release` no longer shows frame figures; `make edit` does.

## Decision: an edit is a component's new value

**Taken for you, not confirmed.** Built. Replaces [the editor edits the world directly](#decision-the-editor-edits-the-world-directly-until-control-is-built).

- **What:** a change to a `Transform`, `Shape` or `Name` from the properties, hierarchy or Entity menu is an `Edit` posted to `application::Commands`, which applies the queue between frames and keeps the value from before for undo. Undoing an added component removes it. Edits of one drag are one undo step, and `editor.ini` sets how many steps are kept. The Entity menu's create, duplicate and delete still write the `World` directly and cannot be undone. Nothing is saved.
- **Why:** undo needs only the old value, so no class for each command. Rejected for now: the `Command` class with tickets in [Commands](#commands), which nothing needs until a command takes more than one frame. Also rejected: deleting the game's entities or removing its components, which leaves a game reading a null component.
- **How:** the editor owns one `Commands` and applies it in `EditorWindow::Draw`, after its panels and outside any world loop; no panel writes the world. The queue moves out of the editor when `control` is built, as [commands and type descriptions sit below the editor](#decision-commands-and-type-descriptions-sit-below-the-editor) says.
- **Impact:** a running game may overwrite an edit on its next update. Undo for create, duplicate and delete, and editing game components, need more kinds of edit.

## Decision: the move gizmo is ImGuizmo over the Game view

**Approved by the owner on 2027-01-01: adding ImGuizmo.** Built.

- **What:** the selected entity that has a `Transform` gets a translate gizmo over the Game picture, in world space. A drag posts `Edit`s to `application::Commands`, so one drag is one undo step. The Move tool is the only tool.
- **Why:** an existing library is quicker than handles of our own, which was rejected. Release 1.10 is the newest release tag that compiles with the pinned Dear ImGui.
- **How:** `vendor/imguizmo` is a shallow submodule; only `ImGuizmo.cpp` is built, linked to the editor alone, so no game or `dist` build has it. `DebugReport` also carries the camera's up direction, field of view, near and far, from which the editor makes the view and projection matrices.
- **Impact:** a running game may move the entity back, so pause first. The Game view is the game's camera: an entity outside its picture has no gizmo to grab.

## Decision: the Scene tab draws the world with the editor's own camera

**While the owner is away.** Built.

- **What:** `EditorWindow::ViewCamera` may give `Application` a camera for the next frame. The world is then drawn with it, without the game's overlay and HUD, and the cursor is released. The editor gives one while the `Scene` tab shows; the `Game` tab shows what the player sees, as before. In the Scene tab the game gets no keys or mouse.
- **Why:** one picture serves both tabs, so the renderer needs no second target. Rejected: two pictures in one frame, until someone needs both views side by side. When both tabs show, the Scene tab has the picture and the Game tab says so.
- **How:** the editor keeps position, yaw and pitch; it starts at the game's camera when the tab is first shown. A click casts a ray through the picture against each shown shape: a box, or a model's own triangles. `ModelLibrary` keeps a model's corners only when an editor is there. `DebugPointer` also carries the right button, the fly keys and `F`.
- **Impact:** selecting and framing reach entities with a `Shape`; a game's own drawing outside the world is not in the Scene tab. The jet game's models are held in memory a second time in the editor. Looking stops at the window's edge, as the cursor is not captured.

## Decision: Q, W, E and R choose the tool, and a drag writes only what its tool changes

**While the owner is away.** Built. It extends [the move gizmo](#decision-the-move-gizmo-is-imguizmo-over-the-game-view), in which Move was the only tool.

- **What:** Select (`Q`) shows no gizmo; Move (`W`), Rotate (`E`) and Scale (`R`) show theirs in both views. The toolbar also switches World and Local axes, and Snap. The keys act in the Scene tab or while the game is paused.
- **Why:** a running game owns the keys in the Game tab. Writing only position, rotation or scale keeps a turn from nudging the other two through rounding.
- **How:** typed characters choose the tool, so the engine hands the editor nothing new. Move and Rotate draw from position and rotation alone, so a flat entity still has a gizmo. A mirrored axis stays mirrored. The snap steps are `[gizmo]` in `config/editor.ini`.
- **Impact:** scaling is always along the entity's own axes. An axis of size 0 is drawn as 0.001.

## Decision: the editor saves what it made, and Stop starts the game again

**While the owner is away.** Built. It stands until the engine has its own [scene files](world.md#scene-files), which need `PersistentId`, component names and a JSON reader; none exists.

- **What:** Save writes the entities made in the editor to `scenes/main.scene` in the project, and the editor opens it at start. Stop puts every entity back as it was when Play began, or as it was last saved or opened, asks the game to return to its start through `application::Game::OnStop`, runs one update and holds there.
- **Why:** a game makes its own entities and gives them no lasting id, so an edit to one cannot be named in a file. Putting component values back is not enough to restart a game, because the game keeps state of its own.
- **How:** the file is an INI text, version 1, read with the `Config` the editor already has. Reading takes at most 256 KB and builds the whole scene aside: one bad or missing value leaves the scene as it was, and Save then refuses to replace that file. A value past a million, a number that is not finite and a name over 100 characters are refused. A mesh is saved by its pack name; one the game generated has none and is saved as a box, with a warning.
- **Impact:** a packaged game does not read the file. Save works while the game runs, unlike [the design](#play-pause-and-stop), because only editor-made entities are written and the editor opens with the game already running. Stop and Open scene clear undo. A game without `OnStop` keeps its own state. A component added to one of the game's entities stays after Stop. Nothing asks before Open scene or Quit drops unsaved work.

## Decision: a parent is a component the editor follows

**While the owner is away.** Built. It adds to [an edit is a component's new value](#decision-an-edit-is-a-components-new-value).

- **What:** `world::Parent` names an entity's parent. `Transform` stays in world space; the editor moves children when their parent's transform changes. `application::Commands` also records a created or destroyed entity, so both can be undone.
- **Why:** the renderer, picking, gizmos and games read `Transform` as the world place, and a parent-relative one would change each of them. Rejected for the same reason: the transform pass in [scene](world.md#scene-files), which stays unbuilt. A history of its own in the editor was rejected, as it could not keep the order of edits.
- **How:** the editor remembers each child's place beside its parent, and takes it again whenever the child is moved by itself. Undoing a delete makes a new `EntityId`, which `Commands` writes into its history and into every `Parent`, and reports through `TakeRevived`. The scene file names a parent by its number in the file; a missing or looping one refuses the whole file.
- **Impact:** a game does not move children. Only entities made in the editor take or give a parent. Shear from an uneven scale is not kept.

## Decision: one editor app loads a game through one entry point

Only the entry point is built.

- **What:** one editor app is to open any project. Each game defines `bfrost::application::CreateGame()` outside `mainModule.cpp`; its own `main` and later the editor both call it. The editor app loading a game as a library is designed, not built.
- **Why:** you approved the standalone editor on 2027-01-02: today a separate editor program is built for each game, and it starts the game when it opens. Rejected: keeping one editor program per game.
- **How:** the steps are tracked in [#198](https://github.com/krafterlabs/black-frost/issues/198): entry point, one shared engine library for editor builds, loading the game library with a version check, building and reloading in the editor, and a Mac app.
- **Impact:** a game that does not define `CreateGame` still runs and builds as before, but the standalone editor will not be able to open it.
