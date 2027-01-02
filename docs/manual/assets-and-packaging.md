---
title: "Assets, testing, builds and packaging"
description: "What goes in assetsSrc, how it is cooked, the build kinds, how tests run and what package makes."
updatedAt: 2027-01-02
---

# Assets, testing, builds and packaging

## Assets

Put files in `assetsSrc/`; subfolders are allowed. `test` and `package` cook them into one `assets.pack`.

| Source | Packed as | Notes |
|---|---|---|
| `.glb` | `.mesh` | static triangles with flat colours only; no textures or animation |
| `.obj` with `.mtl` | `.mesh` | colours come from the `.mtl` |
| anything else | unchanged | fonts, WAV files, text |
| hidden files (`.x`) | left out | |

The cooker stops on a link, on two sources that end up with one name (`ship.glb` and `ship.obj`) and on a broken mesh, naming the file. In code, `context.Models.Find("ship")` loads `ship.mesh`; `context.Assets.Find("name.ext")` returns a file's bytes. The pack is compressed and scrambled, which hides nothing from a determined reader.

Rime Run's models are made from scripts in `games/jetFighter/models/`; the committed `.glb` files in its `assetsSrc/` are what the build reads.

## Testing

```bash
bfrostTool test mygame                    # debug
bfrostTool test mygame --config release   # or dist
```

It builds the game and runs every `tests/*Test.cpp` (doctest). The fakes `<testing/fakeRenderer.h>`, `fakeAudio.h` and `fakeWindow.h` replace the window and sound; see the [example](gameplay.md#example-collect-the-coins). For the engine itself, `make test` runs what CI runs ([contributing](../../CONTRIBUTING.md)).

## Build kinds

| Kind | Optimised | Asserts and editor tools | Use |
|---|---|---|---|
| `debug` | no | yes | tests, the editor |
| `release` | yes | yes | playing with logs while developing |
| `dist` | yes, link-time | no | what you ship |

## Packaging

```bash
bfrostTool package mygame
```

It always builds `dist` and writes `dist/<Name>.app`: the program, `assets.pack`, `engine.ini` (the engine's values with yours on top) and licences. On a Mac it also writes `dist/<Name>-mac.zip`. It refuses secrets such as `user.ini`, `.env` files and keys, and links.

Not built: signing, installers, your own icon, web, Windows, and a Linux archive of a game. Details: [game tooling](../design/modules/game-tooling.md).
