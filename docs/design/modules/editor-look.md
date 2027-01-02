---
title: "editor: how it looks and how its layout is set"
description: "The approved design picture, the review it answers, the colour and size rules, and what config/editor.ini controls."
updatedAt: 2027-01-01
---

# editor: how it looks and how its layout is set

> **Context**: The design the editor is built to. Up: [the editor](editor.md).

![The approved editor design](../assets/editor/editor-design.png)

The picture is a mockup: its scene, numbers, log lines, folders and the `Flight` section are sample data. It was made before menus and editing were built. The editor as it is today is shown in the [editor guide](../../editor-guide.md). The editor draws what exists. A control whose feature does not exist is drawn dimmed with the tooltip "not built yet".

## Review it answers

| Finding in the first read-only editor | Answer |
|---|---|
| properties looked editable and were not | name, transform, visibility and box tint edit in place, with undo |
| the game picture left dead space | the picture takes the panel's size |
| the log had no filter, search or clear | console level chips with counts, a filter and a clear button |
| the content browser was a wall of boxes | folder tree, breadcrumbs, type icons, two-line names, one case rule for every search |
| panels barely separated; dim text too weak | gap, border, soft shadow; `#8B94A1` for the third text level |
| select in view, gizmos, undo, scene save | selecting in the Scene tab, the move, rotate and scale gizmos undo and saving the editor's entities are built; the rest each need an engine change or a new feature ([TODO](../../TODO.md)) |

## Colours

| Token | Dark | Use |
|---|---|---|
| gap, bar, tab strip | `#0B0D10`, `#121418`, `#111317` | between panels, menu and status, behind tabs |
| field, panel, header, hover | `#0F1114`, `#171A1F`, `#20252C`, `#272C34` | |
| line, edge | `#282D35`, `#2E343D` | panel and field borders |
| text, soft, dim, off | `#E6E9EE`, `#AEB6C2`, `#8B94A1`, `#626B77` | `off` for disabled only |
| accent, on accent | `#F2A63B`, `#17130B` | selection and active tab |
| axis x, y, z | `#B5403C`, `#48792A`, `#2F66AD` | tags |
| water, model, gate, folder | `#6AA9F0`, `#B98CF0`, `#46C4B2`, `#E3B25F` | small icons and section stripes only |
| info, warning, error | `#8FB8E8`, `#F0C654`, `#FF7B72` | log, always with an icon |

All colours are in `source/editor/src/imgui/theme.cpp`; `theme = light` picks the light set.

## Type and icons

Roboto Medium, 13 px (`fontSize`); small text is one and two pixels less. Icons are [Font Awesome Free](https://fontawesome.com) 6.7.2, solid, under SIL OFL 1.1, merged into the text font. The file and its licence are in `source/editor/assets/`; they are copied beside the editor and are never in a game package.

## Layout

[`config/editor.ini`](../../../config/editor.ini) sets the layout, and `config/editorUser.ini` overrides it, as does a layout saved from the editor's File menu (`config/editorLayout.ini` beside the app), which wins until it is forgotten. A value out of range is brought inside it with a warning, and an unknown panel name is skipped with a warning.

| Section | Sets |
|---|---|
| `[panels]` | the area of each panel, its tab order, which tabs are in front, which panels start closed |
| `[layout]` | the four split shares |
| `[bars]` | menu height; toolbar and status bar shown and their heights |
| `[sizes]` | tab height, gap, corner radius, padding, row heights, folder tree and tile widths |
| `[look]`, `[text]` | scale, theme, shadows, font size |
| `[log]` | how many lines the console keeps (500) |
| `[camera]` | the Scene view camera's fly and look speed |
| `[gizmo]` | the snap steps for move, turn and scale |
| `[edit]` | how many edits Undo keeps (256) |

A panel named twice stays in the first area listed, so moving a panel in `editorUser.ini` means setting both areas.

Fixed in code: the menu bar is always shown; the five areas and how they split; the toolbar's buttons and their order; the columns inside the hierarchy, properties and console rows; the content tile's picture and height; the viewport bar above the game's picture; the shadow's size and strength; colours, apart from the two themes.
