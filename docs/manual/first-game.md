---
title: "Your first game"
description: "Make a project, test it, package it, run it, and what every file in it is for."
updatedAt: 2027-01-02
---

# Your first game

[Install the engine](install.md) first. Below, `bfrostTool` is `build/sdk/bin/bfrostTool` in a clone, or on your `PATH` from an archive. Run the commands from the clone's folder, or anywhere once it is on your `PATH`.

```bash
bfrostTool new ../mygame
bfrostTool test ../mygame
bfrostTool package ../mygame
```

Run it:

```bash
open ../mygame/dist/Mygame.app                      # Mac
../mygame/dist/Mygame.app/Contents/MacOS/Mygame     # Linux, needs a display
```

A box moves with the arrow keys or A and D. On Linux, `package` warns `no zip outside macOS`; the app folder is complete.

Next: [write gameplay](gameplay.md), or open it in the [editor](../editor-guide.md).

## Project layout

The folder must be missing or empty. Its name (letters and digits, first letter raised) is the game's name.

| Path | Holds | Yours to edit |
|---|---|---|
| `game.json` | `name` and `engine`, which must equal `bfrostTool --version` | yes |
| `src/mainModule.cpp` | `main`: the window title and `runtime::Run` | yes |
| `src/newGame.h`, `newGame.cpp` | the game | yes |
| `tests/` | every `*Test.cpp` is a test program | yes |
| `assetsSrc/` | [assets](assets-and-packaging.md#assets), packed into the game | yes |
| `config/engine.ini` | only the [settings](settings.md) this game changes | yes |
| `shaders/` | optional `*.hlsl` pixel shaders; not created for you | yes |
| `README.md`, `AGENTS.md`, `CLAUDE.md`, `.gitignore` | commands, and the [agent guide](../agent-guide.md) | yes |
| `build/`, `dist/` | generated | no |

There is no build file to write: every source and test is found by its folder.

## Rime Run, the game in the repository

```bash
make run                   # the editor's Projects screen
make run game              # the game itself; logs stay in the terminal
make run game CONFIG=dist  # the shipped build
```

On the start screen choose with W and S or the arrows, start with Enter, mute with M. [All controls](../design/game/rime-run.md#controls). Best times are not kept yet.
