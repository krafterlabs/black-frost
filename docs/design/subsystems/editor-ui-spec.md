---
title: "Editor UI Spec"
description: "How the first editor looks and behaves: panels, resizing, colours, sizes, controls and what to check. Behaviour of play, undo and commands is in Editor Design. Final design, approved on 2026-12-27; nothing is built."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Editor UI Spec

> **Context**: How the first editor looks and behaves: panels, resizing, colours, sizes, controls and what to check. Behaviour of play, undo and commands is in [Editor Design](editor-design.md). **Final** design, approved on 2026-12-27; nothing is built.

## The short answer

One window in the shape Unity, [Hazel](https://hazelengine.com/) and [O3DE](https://docs.o3de.org/docs/welcome-guide/tours/editor-tour/) (the successor to Amazon Lumberyard) share: hierarchy left, viewport centre, inspector right, assets and console below. Each panel is a compact rounded tile, the dark theme is **Graphite**, and colour is only for the game, Play, Stop and the axes. Open [editor-screens.html](../assets/editor/editor-screens.html) to drag the gaps and press Play.

## Only what the first game needs

| In | Later, when a game needs it |
|---|---|
| Hierarchy, Scene and Game views, move, rotate, scale | materials and lights (3D) |
| Inspector: transform, sprite, body, camera | camera event timeline |
| Assets (sprites, tiles, sound), console | profiler tab (the [overlay](../lld/debug.md) already shows it) |
| Play, pause, step, stop, undo, redo, save | preferences window, layout presets, theme files, tile painting |

## Layout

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

## Feels native

| Point | macOS | Linux |
|---|---|---|
| Title bar | hidden; the toolbar holds the window buttons and the scene name | system title bar, toolbar below it |
| Menu | the system menu bar (File, Edit, View, Window) | a menu button in the toolbar |
| Font | Inter and one icon font, shipped with the editor | same |
| Keys | `Cmd` | `Ctrl` |
| Theme | follows the system light or dark setting | same |

Dear ImGui gives neither the system menu bar nor a hidden title bar; both need a small platform file. The mockup uses the system font and its own drawn icons, and draws no menu. None of this is tried.

## Colour tokens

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

## Sizes and text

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

## Controls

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

## Built in Dear ImGui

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
| Theme | `ImGuiStyle` set once from the tokens, in `editor/src/shell/Theme.cpp` | |
| Toolbar in the macOS title bar, system menu | a small Cocoa file and an SDL drag area | `BeginMainMenuBar` draws ImGui's own menu, not the system one |

Panels cannot be torn off or rearranged. Add docking only if that is missed.

**Prove first**, in a throwaway window before any panel: rounded tiles with draggable gaps, the rounded game picture, and the title bar on macOS.

## Done means

- The screens match the mockup at 1440 by 900 in dark and light.
- Every gap drags, stops at its limits and survives a restart.
- Nothing is cut off at 1280 by 720.

## Key takeaways

- The familiar engine layout in rounded tiles, with only today's features. An AI UI/UX reviewer saw the earlier square version, not this one.
