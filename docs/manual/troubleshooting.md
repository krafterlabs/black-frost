---
title: "Troubleshooting"
description: "Real errors from installing, building, running and committing, and what fixes each."
updatedAt: 2027-01-02
---

# Troubleshooting

## Installing and building

| You see | Cause | Do |
|---|---|---|
| `No settings for the GNU compiler` | CMake picked GCC | `export CC=clang CXX=clang++`, remove the game's `build/` folder, run again |
| `CMAKE_CXX_COMPILER_AR-NOTFOUND: not found`, on `package` or a release install | `llvm-ar` is missing | install `llvm` (Ubuntu: `sudo apt-get install llvm`), remove `build/`, run again |
| `vendor/... is missing` | libraries not fetched | `make setup` (needs the network) |
| `install these yourself, there is no Homebrew here` | `setup` installs tools only with Homebrew | install the named tools ([install](install.md)) |
| `warning: cmake is 3.28.3, pinned 4.5.2` and the like | versions differ | nothing; the build goes on |
| `built bin/Debug-macos-x86_64/` on Linux | the output folders are named `macos` on Linux too | nothing |
| a game refuses the engine version | `engine` in `game.json` differs | set it to what `bfrostTool --version` prints |

## Running

| You see | Do |
|---|---|
| `The DISPLAY environment variable is missing` and `window not opened` | run from a desktop session (X11, or XWayland) |
| no `bfrostTool` or `bfrostEdit` | add the installed `bin/` to `PATH`; a clone has `build/sdk/bin/bfrostTool` and uses `./bfrost edit` instead of `bfrostEdit` |
| no log in the terminal | `package` builds `dist`; use `make run GAME=<name> CONFIG=release`, or read the log file ([settings](settings.md)) |

## Checks and commits

| You see | Do |
|---|---|
| hundreds of `clang-format` errors in untouched files | your `clang-format` is too old (18 reports them); use 20, as CI and the [dev container](../../.devcontainer/devcontainer.json) do, or a newer one on a Mac |
| `missing .../clang-tidy. Install: brew install llvm` on Linux | put `clang-tidy` on your `PATH` (Ubuntu: `clang-tidy-20`, then `export PATH=/usr/lib/llvm-20/bin:$PATH`), or work in the dev container |
| `... is not installed` | `make setup FOR="build web check"` (Mac) |
| `not formatted` | run the command it prints, then commit again |
| `the architecture pages were redrawn` or `... is stale` | `python3 tools/architecture.py`, stage the files, commit again |
| `make check` ends in errors from Emscripten headers at the web lint | known fault, [#175](https://github.com/krafterlabs/black-frost/issues/175); the builds and tests before it have passed |
| commit refused otherwise | `./bfrost check --staged` and fix the first failure |
| editor shows errors that the build does not | `make setup` (`FOR=web` for web files); needed after `make clean` |
| a library is not at its pinned commit | `git submodule update --init --depth 1` |
