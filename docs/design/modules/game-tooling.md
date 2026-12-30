---
title: "Game tooling: building and shipping a game"
description: "How a game is made with the engine alone, and the tool that turns its folder into something to share."
updatedAt: 2026-12-30
---

# Game tooling: building and shipping a game

> **Built for Mac: T1 to T4. Not built: web (T5) and the editor button (T6).** Up: [start here](../start-here.md).

## The short answer

A game is its own project, outside the engine's build. The engine ships one tool, `bfrostTool`, that turns a game folder into a Mac app (a web folder is designed, not built). The game maker writes no build file. The tool lives in `source/tooling/`; the root `tools/` only builds and checks this repository.

## How others do it

| Engine | A game project is | Game code | Shipping | What players get |
|---|---|---|---|---|
| Unreal | a `.uproject` with its own folders ([game code](https://dev.epicgames.com/documentation/unreal-engine/managing-game-code-in-unreal-engine)) | C++, compiled against the engine | editor menu or `BuildCookRun`: build, cook, stage, package, deploy, run ([build operations](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine)) | the platform's package |
| Unity | `Assets/` and `ProjectSettings/` ([folders](https://docs.unity.com/en-us/engine/6000.3/manual/get-started/project-configuration/default-directories)) | C# scripts | editor, or `-batchmode` with `-build` or `-executeMethod` ([arguments](https://docs.unity.com/en-us/engine/current/manual/unity-editor/command-line-arguments/editor)) | for example a `.app`, or a WebGL folder |
| Hazel | a project opened in the editor, Hazelnut | C# scripts | File, Build All makes the data; a separate Hazel-Runtime program plays it ([runtime and shipping](https://docs.hazelengine.com/WorkingWithinHazel/RuntimeShipping)) | the runtime plus the built data |

Not confirmed: the Hazel row comes from search excerpts, as the page did not load. Its distributed file list, platforms and command line are unknown to us. Unreal's per-game `*.Build.cs` files are from memory.

**What we copy:** one pipeline behind both a command and an editor button; cooked data, not source files, in the package; a game folder that holds no engine files.

## A game project

```text
myGame/
  game.json      {"name": "MyGame", "engine": "0.1.0"}
  src/           C++; mainModule.cpp holds main and creates the game
  assetsSrc/     source files; optional
  shaders/       *.hlsl pixel shaders, with shared *.hlsli in shaders/common/; optional
  config/        engine.ini, only the settings the game changes; optional
  tests/         *Test.cpp
  build/         generated; not in Git
  dist/          packages; not in Git
```

No engine file and no hand-written `CMakeLists.txt`, preset or web page. Sources and tests are found by their folder.

| What | Rule |
|---|---|
| `name` | letters and digits, starting with a letter; names the program and the app |
| `engine` | must be exactly the installed engine's version |
| `src/mainModule.cpp` | calls `bfrost::runtime::Run` with the window title and the game; the title is in the code, not in `game.json` |
| `shaders/<file>.hlsl` | its `PixelMain` becomes `#include <shaders/<file>_pixel.h>` and `bfrost::shaders::<FILE>_PIXEL`; game vertex shaders are not built |
| game code | strict warnings, not errors |

## The command

```bash
make install
build/sdk/bin/bfrostTool test myGame
build/sdk/bin/bfrostTool package myGame
```

`make install` (`./bfrost install`) writes the engine package, one folder per build kind, and `bfrostTool` to `build/sdk/`. `test` takes `--config debug` (default), `release` or `dist`. `package` takes only `--platform mac` and always builds `dist`, the build kind that is shipped. The editor's Ship button, designed for later, calls the same library.

The game maker needs that folder, Apple's C++ compiler, CMake, Ninja, `glslang` and `spirv-cross`.

## Pipeline

A step that fails stops the run and names the file.

| # | Step | Does |
|---|---|---|
| 1 | Configure | runs the one game `CMakeLists.txt`, the same for every game, which finds the engine package and checks `game.json` and the engine version |
| 2 | Compile | builds `src/`, `shaders/` and `tests/` into `build/<kind>/` against the installed engine |
| 3 | Cook | turns `assetsSrc/` into [`assets.pack`](formats.md#decision-packed-assets-are-converted-compressed-and-scrambled): `.obj` and its `.mtl` colours into `.mesh`, other files as they are; hidden files are left out |
| 4 | Stage | copies only listed files into `build/stage/`: program, pack, `engine.ini` with the game's values over the engine's, licences, icon, version stamp, `Info.plist` |
| 5 | Check | refuses `user.ini`, `.env*`, `.pem`, `.key` and `.p12` files, links, any file holding your home folder's path, a missing licence, a version stamp that does not match the program, and a program without the splash marker |
| 6 | Package | moves the app to `dist/<Name>.app` and zips it to `dist/<Name>-mac.zip` with `ditto` |

The cooker refuses links, two sources with one name and a broken mesh, naming the line. The app is unsigned, uses the Blackfrost icon (a game's own icon is not built) and writes its log inside itself.

Not checked: keys inside file contents, and paths inside a packed asset, which the pack scrambles. Not covered: signing, installers, Windows, Linux, phones and web.

## What tooling is written in

```text
source/tooling/
  assets/     cooks source files and writes the pack
  package/    the pipeline above
  cli/        bfrostTool, a thin front
cmake/
  install.cmake     the engine's own: describes and installs its package
  game/             every CMake file that exists for building or packaging a game
    CMakeLists.txt  the one game build, installed beside bfrostTool in build/sdk/game/
    tool.cmake      builds bfrostTool against the package
tests/tooling/
  assets/  package/   the tool's C++ tests, beside the Python tests of tools/
```

- **C++**, so the editor button and the command run the same code with no Python install. Python stays for this repository's own `tools/`.
- Tooling uses the engine; the engine cannot use tooling, as they are separate builds.
- The pack format is in one header, `assets/packFormat.h`, shared by reader and writer. Compression is raylib's, behind `assets::Deflate`.

## Testing a game

`bfrostTool test` builds every `tests/*Test.cpp` against the game and the engine, then runs them with CTest. The package holds the engine's test fakes as `<testing/fakeAudio.h>`, `fakeRenderer.h`, `fakeWindow.h` and `meshPack.h`. A packaged game is checked by starting it, by hand.

## The test game in this repository

`games/jetFighter/` is treated as a stranger's project: `bfrostTool test games/jetFighter`, then `bfrostTool package games/jetFighter`. The root `CMakeLists.txt`, `cmake/engine.cmake` and `make check` never build it; one tool test reads its jet model.

## Decision: a game is a separate project that the engine's tool builds

- **What:** a game is a folder with no engine file and no hand-written build file. `bfrostTool`, in `source/tooling/`, configures, compiles, cooks, stages, checks and packages it.
- **Why:** you chose this on 2026-12-30: games here only test the engine and are never part of its build. Rejected: games listed in the engine's CMake; a `CMakeLists.txt` and user preset per game, which each maker must keep right; a Python packager, which the editor could not call without Python; a build system of our own.
- **How:** see [decision 127](#decision-the-tool-builds-a-game-with-cmake-against-the-installed-engine). The pipeline is one library with a command-line front, and later the editor.
- **Impact:** replaces `source/tools/` in [layout](../build/layout.md#programs-and-tools), the hand-written game files there and in [how a game uses the engine](../build/build-and-ship.md#how-a-game-uses-the-engine), and narrows [decision 106](../build/tooling.md#decision-the-tooling-lives-in-tools-split-by-job) to the root `tools/`. [Decision 110](../build/build-system.md#decision-cmake-builds-the-engine-and-the-runtime-only) stands. The tool itself is built by the engine's CMake.

## Decision: the game build uses no CMake

- **What:** `bfrostTool` builds a game without CMake. The engine itself is still built by CMake.
- **Why:** you chose this on 2026-12-30: the engine's tool builds games. Rejected: generated CMake files hidden in `build/`; a compile scheduler of our own. Unreal builds games with its own [UnrealBuildTool](https://dev.epicgames.com/documentation/unreal-engine/compiling-game-projects-in-unreal-engine-using-cplusplus) and Unity with its own [build pipeline](https://docs.unity3d.com/6000.1/Documentation/Manual/incremental-build-pipeline.html), and both drive a native compiler.
- **How:** the tool writes `build/build.ninja` and runs Ninja, which calls clang and the shader tools. Ninja is our proposal, not yet confirmed by you.
- **Impact:** the engine build must produce a folder of headers, libraries and tools. Flags the engine and a game share have to reach the tool from that folder.

## Decision: the tool builds a game with CMake against the installed engine

Replaces decision 126.

- **What:** the engine is installed as a package (headers, libraries, shader tools). The package holds one game `CMakeLists.txt`, the same for every game; `bfrostTool` runs it with the game folder as an argument and `build/` for the output. The game maker writes and reads none of them, and the engine knows nothing about any game or about the tool.
- **Why:** you chose this on 2026-12-30: use CMake as other engines do, without tying it to the core engine. [O3DE](https://docs.o3de.org/docs/user-guide/build/distributable-engine/) builds a project against an installed engine with CMake. Rejected: no CMake (decision 126), which means writing the compile rules ourselves; adding the engine's source folder to the game's build, which ties the two builds together.
- **How:** an install step in the engine's CMake writes the package; that one file calls `find_package`, finds sources, shaders and tests by their folder, and reads the name from `game.json`. No CMake file is written per game.
- **Impact:** an engine change reaches a game only after the engine is installed again.

## Decision: the tool is its own build, against the installed engine

Replaces the last sentence of the Impact of the first decision above.

- **What:** `bfrostTool` is configured by `cmake/game/tool.cmake` as a separate project that finds the installed engine package, as a game does.
- **Why:** the engine's build must never name the tool. Rejected: a tooling layer in `cmake/engine.cmake`.
- **How:** `tools/builder.py` installs the engine, copies `cmake/game/tool.cmake` into `bin-int/tooling/project/` as its `CMakeLists.txt`, and builds it. `make check` does this with a debug package.
- **Impact:** the tool sees only what the package holds, so a gap in the package fails the check.

## Decision: the game build has its own CMake, apart from the engine's

- **What:** every CMake file that exists to build or package a game is in `cmake/game/`. Engine CMake files include nothing from it and hold no game logic, condition or function. The game side reads the installed engine package, never the engine's source CMake files.
- **Why:** you chose this: a tool that builds games has its own set of CMake files, so the engine's stay clean. Rejected: game files beside the engine's; export names and include folders for the package set in `engine.cmake`, `modules.cmake` and `libraries.cmake`.
- **How:** `cmake/install.cmake`, included by one line of the root file, holds all the engine needs to describe and install its package. `cmake/settings.cmake` includes the compiler file from its own folder, so the installed copy works. `tools/rules.py` refuses an engine CMake file that names `cmake/game/`.
- **Impact:** the game build wraps the package's shader function, which looks for its files under the project's source folder. `cmake/game/CMakeLists.txt` is a second `CMakeLists.txt`, which the CMake rule CMK-01 does not allow for yet.

## Tasks

| # | What | Done when | Priority | State |
|---|---|---|---|---|
| T1 | The engine build writes a folder an outside game can use | a tiny project outside the repository builds and starts | P0 | Built |
| T2 | `bfrostTool` configure, compile and `test`; publish test fakes | `bfrostTool test games/jetFighter` passes | P0 | Built |
| T3 | Pack format in one header; C++ cooker | a test packs `jet.obj` and the engine reads it back | P0 | Built; `tools/packer.py` is removed |
| T4 | Stage, check, package for Mac | the refusal tests pass and the app opens | P0 | Built; started from a terminal, not watched on screen |
| T5 | The same for web | the folder plays in a browser from a static server | P1 | Not built: no `--platform web`, no `.data` |
| T6 | Editor Ship button | the button makes the same package | P2 | Not built: waits for the editor |

## Open questions

1. **Does CI build the test game?** Recommended: yes, in a separate job after `make check`. No such job exists, so the test game can rot unseen.
