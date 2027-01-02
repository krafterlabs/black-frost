---
title: "Editor guide: using the Blackfrost editor"
description: "How to open a game in the editor, what every panel and screen does, and what is not built."
updatedAt: 2027-01-02
---

# Editor guide

The editor runs your game inside a window and lets you look at it and change it. It opens stopped, after running the game for its first half second so it can load; **Play** starts it. **Only the entities you make in it are saved** ([below](#save-open-and-stop)), and a running game may overwrite what it moves itself, so pause first.

## Open it

| You have | Command |
|---|---|
| a clone | `./bfrost edit jetFighter`, `./bfrost edit ../mygame`, or `make run` to pick from the Projects screen (`GAME=<name or folder>` opens one) |
| an installed engine | `bfrostEdit ../mygame` |

The command installs the engine, packages and tests the game, then opens it. The first start takes a few minutes.

![The editor with an entity selected](images/editor.png)

Every editor setting: [settings](manual/settings.md).

## Panels

| Panel | What you can do |
|---|---|
| Hierarchy | search; click an entity to select it; click the eye to hide or show it; click a group to open it |
| Properties | rename; change position, rotation, scale, visibility and a box's tint; add a missing `Transform` or `Shape`. Drag a number, or double-click to type |
| Scene | look at the world from your own camera ([below](#the-scene-tab)); click to select; drag the selected entity by its [gizmo](#move-turn-and-scale) |
| Game | watch the game as the player sees it, with frames a second, entities and draws; drag the selected entity by its [gizmo](#move-turn-and-scale) |
| Content browser | browse `assetsSrc/` and `config/` beside the editor, read again every two seconds; search; double-click a `.txt`, `.ini`, `.md` or `.json` file to read it |
| Console | filter by level or text; clear |
| Statistics | frame time and graph, what a frame drew, memory, uptime, version |

Drag a tab to move a panel and an edge to resize it. Close a panel with its cross and reopen it from **View**.

## The Scene tab

![The Scene tab with an entity clicked and selected](images/editor-scene.jpg)

| Do | How |
|---|---|
| Look around | hold the right button and drag |
| Fly | while held: `W` `A` `S` `D`, `Q` down, `E` up; `Shift` is four times faster |
| Change the fly speed | turn the wheel while held; the bar shows it |
| Move nearer or away | turn the wheel |
| Select | click a shape; click the empty sky to select nothing |
| Frame the selection | `F`, or **Entity, Frame selection** |
| Go back to the game's view | the camera icon above the picture |
| Switch Scene and Game | the tabs, or **Editor camera** in the toolbar |

The camera starts where the game's camera is. The game keeps running but gets no keys or mouse, and its heads-up display is not drawn; pause it to place things. A drag that reaches the window's edge stops: let go and drag again. `flySpeed` and `lookSpeed` are in [`config/editor.ini`](../config/editor.ini).

## Menus

| Menu | Works today |
|---|---|
| File | open and save the scene, reload editor settings, save or forget the layout, copy the assets path, open the project in your code editor, quit |
| Edit | undo, redo, settings, copy entity name, transform or mesh name |
| View | show or hide panels, toolbar and status bar |
| Entity | find, select next or previous, create a box, duplicate, show or hide, delete (only entities you made here), frame selection |
| Run | pause, play, step, stop, build screen, build and test, package, run the packaged game, stop the build, game volume, log levels |
| Window | statistics, all panels, reset layout |
| Help | controls, about |

Not built, and greyed: the in-editor guide.

## Save, open and Stop

![The editor stopped, with a saved box](images/editor-stop.jpg)

| Do | How | What happens |
|---|---|---|
| Save | `Cmd` + `S`, **Save** in the toolbar, **File, Save scene** | the entities you made are written to `scenes/main.scene` in your project |
| Open | **File, Open scene**; also done when the editor starts | the entities you made are replaced by the saved ones |
| Stop | **Stop** in the toolbar, **Run, Stop** | the game goes back to its start screen and waits; the scene is as it was when you last pressed Play, saved or opened it |

- Changes to the game's own entities (the jet, the water) are never saved.
- Edits made while playing or paused are discarded at Stop. Edits made while stopped are kept.
- Stop and Open clear undo. Nothing asks before they, or Quit, drop work you have not saved.
- A copy of a mesh the game generated is saved as a box; the Console says which.
- The packaged game does not read the scene file.
- A scene file that cannot be read is reported in the Console and left as it is: Save is refused until you fix or move it.

## Move, turn and scale

![The rotate gizmo on a selected entity with Snap on](images/editor-rotate.jpg)

| Tool | Key | Drag |
|---|---|---|
| Select | `Q` | nothing: no gizmo |
| Move | `W` | an arrow for one axis, a square for a plane, the centre to move across the view |
| Rotate | `E` | a ring for one axis, the outer ring to turn about the view |
| Scale | `R` | an axis, or the centre for all three |

- The keys work in the Scene tab, or in the Game tab while the game is paused; the toolbar works always.
- **World** and **Local** choose the world's axes or the entity's own. Scale always uses the entity's own.
- **Snap** moves, turns and scales in steps: `moveStep` (1), `turnStep` (15 degrees) and `scaleStep` (0.1 of the size at the start of the drag), in `config/editor.ini` or the Settings screen.
- One drag is one undo step.

## Parents

![A box under another in the Hierarchy](images/editor-parent.jpg)

Drag a row onto another in the Hierarchy to make it a child; **Entity, Unparent** lets it go. A child moves, turns and grows with its parent, and can still be moved by itself. Only entities you made here can be parents or children. Deleting a parent leaves its children where they are, and Undo joins them again. A search lists every entity on its own line.

## Pause, step and undo

| Do | Key (`Ctrl` works wherever `Cmd` is shown) | Toolbar or menu |
|---|---|---|
| Pause or play | `Cmd` + `.` | Pause, Play; Run menu |
| Run one update of 1/60 s while paused | none | Step |
| Undo | `Cmd` + `Z` | Undo; Edit menu |
| Redo | `Shift` + `Cmd` + `Z` | Redo; Edit menu |
| Edit text in a field | arrows, `Home`, `End`, `Delete`, `Enter`, `Escape`, `Tab`; `Cmd` + `A`, `C`, `X`, `V`, `Z` | |
| Save the scene | `Cmd` + `S` | Save; File menu |

Besides these, the [tool keys](#move-turn-and-scale) and the Scene tab's keys, there are no other keyboard shortcuts. These are not built and are greyed, with a `not built yet` tooltip: Lit, Wireframe and the grid above the picture; and the camera icon and Speed above the Game view. Every button in the toolbar works.

- A paused game is drawn but not updated; its sounds are held until it runs again. The game gets no keys while `Cmd` or `Ctrl` is held.
- Undo takes back create, duplicate, delete, parenting and changes to name, transform, visibility, box tint and added components; one drag, of a number or of a gizmo, is one step. Stop and Open scene clear it.
- `sceneMegabytes` in `config/editor.ini` is the largest scene that is saved or opened (16).
- `undoSteps` in `config/editor.ini` sets how many steps are kept (256); File, Reload editor settings applies a change.

## Settings

**Edit, Settings** has two tabs: the engine's values and the editor's.

![Settings screen](images/editor-settings.png)

- Only values that differ are written, to `config/user.ini` and `config/editorChosen.ini` beside the editor, not into your project.
- Editor values apply when you save. Engine values apply at the next start.
- Layout presets: Default, Wide view, Save current. The Code preset is not built.
- To open build errors in your code editor, set its program here. It is never read from the project.

To change the layout for every start, copy lines from [`config/editor.ini`](../config/editor.ini) into `config/editorUser.ini` ([every setting](design/modules/editor-look.md#layout)).

## Build, test, package and run

**Run, Build and package screen.** Choose `debug` or `release`, then **Build and test**. The log fills as it runs; **Stop** cancels and **Copy log** copies it. Errors and warnings are listed with file and line, and a double-click opens your code editor.

![Build and package screen running the tests](images/editor-build.png)

**Package for Mac** makes the app with `bfrostTool`, and **Run packaged game** starts it. Packaging for the web is not built, so its button is greyed.

## Projects screen

```bash
./bfrost hub
```

![Projects screen](images/projects.png)

It lists the projects in `games/`. **Open** starts the editor, **New project** runs `bfrostTool new`, and **Delete** moves the folder to the Trash after you type its name (it needs the `trash` command). It never deletes files itself. Closing this window also closes an editor it opened. Recent projects, templates and a folder picker are not built.
