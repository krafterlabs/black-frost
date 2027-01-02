---
title: "Settings"
description: "Every settings file and every key, for the engine and the editor."
updatedAt: 2027-01-02
---

# Settings

## Files

| File | Read by | Put here |
|---|---|---|
| `config/engine.ini` (engine) | every game | nothing of yours: shared defaults |
| `config/engine.ini` (in your game) | `test`, `package` | only what this game changes |
| `config/user.ini`, beside the `engine.ini` that is read | the running program | your personal values; never committed or packaged |
| `config/editor.ini` | the editor | nothing of yours: shared defaults |
| `config/editorUser.ini` | the editor, after `editor.ini` | your layout and look |
| `config/editorLayout.ini` | the editor, next | written by **File, save layout** |
| `config/editorChosen.ini` | the editor, last | written by **Edit, Settings** |

Later files win. A game reads the `config/` inside its app, or else in the folder it is started from; the editor's files are beside the editor, not in your project. Copy one line with its `[section]`:

```ini
[logLevels]
game = trace
```

An unknown key in `user.ini` is logged. Engine values apply at the next start. The tables below are the comments of the two shared files.

## Engine: `config/engine.ini`

### `[log]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `file` | a path inside the working folder, or empty for no log file | logs/engine.log | The log file, relative to the folder the program runs in. |
| `fileMegabytes` | 0 to 4294967295 | 5 | The file is rotated at this size. |
| `fileCount` | 0 to 4294967295 | 3 | This many old files are kept. |

### `[logLevels]`

Lowest level shown for each channel. Without a line, debug shows trace and up, release and dist info and up.

| Key | Values | Default | Meaning |
|---|---|---|---|
| `engine` | trace, info, warn, error or critical | trace | The `engine` channel. |
| `base` | trace, info, warn, error or critical | trace | The `base` channel. |
| `game` | trace, info, warn, error or critical | trace | The `game` channel. |

### `[window]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `width` | 1 to 16384 | 1280 | Window width. |
| `height` | 1 to 16384 | 720 | Window height. |
| `fps` | 0 to 2147483647 | 0 | Most frames drawn each second; 0 adds no cap. The browser paces the web build. |
| `vsync` | true or false | true | Wait for the screen before showing a frame. |
| `antiAliasing` | true or false | true | Smooth edges with 4x MSAA. |
| `highDpi` | true or false | true | Draw at the screen's pixel density, such as Retina; the web build ignores it. |

### `[time]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `maxFrameSeconds` | 0.001 or more | 0.1 | The longest step one frame may give the game, after a stall. |

### `[audio]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `volume` | 0 to 1 | 1.0 | How loud the game is. |

## Editor: `config/editor.ini`

### `[layout]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `leftWidth` | 0.1 to 0.4 | 0.219 | Share of the window's width taken by the left column. |
| `hierarchyHeight` | 0.1 to 0.9 | 0.472 | Share of the left column's height taken by its top area. |
| `bottomHeight` | 0.1 to 0.6 | 0.338 | Share of the height between the bars taken by the bottom row. |
| `consoleWidth` | 0.2 to 0.8 | 0.424 | Share of the bottom row's width taken by its right area. |

### `[panels]`

Panel names: hierarchy, properties, scene, game, content, console, statistics. Lists are split by commas and their order is the tab order. A panel named twice stays in the first area here, and a panel left out goes back to its usual area.

| Key | Values | Default | Meaning |
|---|---|---|---|
| `leftTop` | panel names | hierarchy | Top of the left column. |
| `leftBottom` | panel names | properties | Bottom of the left column. |
| `centre` | panel names | scene, game | Middle of the window. |
| `bottomLeft` | panel names | content | Left of the bottom row. |
| `bottomRight` | panel names | console, statistics | Right of the bottom row. |
| `front` | panel names | console, game | Tabs shown first; the last one has the focus. |
| `hidden` | panel names | empty | Panels closed at the start; the View menu opens them. |

### `[bars]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `menuHeight` | 24 to 60 | 30 | Height of the menu bar. |
| `toolbar` | true or false | true | Show the toolbar. |
| `toolbarHeight` | 36 to 80 | 46 | Height of the toolbar. |
| `statusBar` | true or false | true | Show the status bar. |
| `statusHeight` | 20 to 60 | 24 | Height of the status bar. |

### `[sizes]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `tabHeight` | 22 to 48 | 30 | Height of a panel's tabs. |
| `panelGap` | 0 to 16 | 4 | Space between panels and around them. |
| `panelRounding` | 0 to 16 | 7 | Corner radius of a panel. |
| `padding` | 0 to 24 | 8 | Space between a panel's edge and its rows. |
| `rowHeight` | 16 to 40 | 22 | Height of a row in the hierarchy and the folder tree. |
| `propertyRowHeight` | 22 to 44 | 26 | Height of a row and a section head in the properties. |
| `consoleRowHeight` | 16 to 40 | 24 | Height of a console line. |
| `folderTreeWidth` | 80 to 400 | 138 | Width of the content browser's folder tree. |
| `tileWidth` | 86 to 200 | 94 | Least width of a content browser tile. |

### `[text]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `fontSize` | 8 to 32 | 13 | Height of the editor's text before uiScale; small text is one and two less. |

### `[log]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `lines` | 1 to 10000 | 500 | Newest log lines the editor shows. |

### `[look]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `uiScale` | 0.5 to 4 | 1.0 | How large the editor is drawn. |
| `theme` | dark or light | dark | Colours of the editor. |
| `shadows` | true or false | true | Soft shadows under panels, menus and the toolbar. |

### `[camera]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `flySpeed` | 0.1 to 1000 | 30 | Units a second the Scene tab's camera flies; the mouse wheel changes it while you fly. |
| `lookSpeed` | 0.01 to 2 | 0.2 | Degrees the camera turns for each pixel of a right drag. |

### `[gizmo]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `moveStep` | 0.01 to 1000 | 1 | With Snap on, a move goes in steps of this many units. |
| `turnStep` | 1 to 90 | 15 | With Snap on, a turn goes in steps of this many degrees. |
| `scaleStep` | 0.01 to 10 | 0.1 | With Snap on, a scale goes in steps of this share of the size it started at. |

### `[edit]`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `undoSteps` | 1 to 10000 | 256 | Edits Undo can take back. |
