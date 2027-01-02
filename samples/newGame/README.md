# New game

A game for the [Blackfrost](https://github.com/krafterlabs/black-frost) engine.

## Commands

Run these in this folder. `bfrostTool` is in the `bin/` of the installed engine (`build/sdk/bin/` in a clone, made by `./bfrost install`); add that folder to your `PATH`. `game.json` records the engine version the game was made with; another version is refused until you change it.

```bash
bfrostTool test .
bfrostTool package .
```

| Command | Does |
|---|---|
| `bfrostTool test .` | builds the debug program into `build/debug/` and runs `tests/` |
| `bfrostTool test . --config release` | the same, optimised; `dist` is the shipped kind |
| `bfrostTool package .` | builds `dist/New game.app`; the zip beside it is made on a Mac only |

Play it: `open "dist/New game.app"` on a Mac. Elsewhere run `"dist/New game.app/Contents/MacOS/New game"`.

Open it in the editor: `bfrostEdit .` with an installed engine, or `./bfrost edit <path to this folder>` from a clone.

## Folders

| Path | Holds |
|---|---|
| `game.json` | the game's name and the engine version it needs |
| `src/` | C++; `mainModule.cpp` starts the game |
| `tests/` | `*Test.cpp`, built and run by `bfrostTool test` |
| `assetsSrc/` | models (`.glb`, or `.obj` with `.mtl`) and other files, packed into the game |
| `config/engine.ini` | only the settings this game changes |
| `shaders/` | optional `*.hlsl` pixel shaders; not created for you |
