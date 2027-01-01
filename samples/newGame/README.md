# New game

A game for the [Blackfrost](https://github.com/krafterlabs/black-frost) engine.

## Commands

Run these in this folder. `bfrostTool` is in `build/sdk/bin/` of the engine's clone, made there by `make install`; add that folder to your `PATH`.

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

Open it in the editor, from the engine's clone: `./bfrost edit <path to this folder>`.

## Folders

| Path | Holds |
|---|---|
| `game.json` | the game's name and the engine version it needs |
| `src/` | C++; `mainModule.cpp` starts the game |
| `tests/` | `*Test.cpp`, built and run by `bfrostTool test` |
| `assetsSrc/` | models (`.glb`, or `.obj` with `.mtl`) and other files, packed into the game |
| `config/engine.ini` | only the settings this game changes |
| `shaders/` | optional `*.hlsl` pixel shaders; not created for you |
