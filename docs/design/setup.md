---
title: "Setup: from a fresh Mac to a building project"
description: "Every step, in order, with what was checked."
updatedAt: 2026-12-27
tags: [type/reference, topic/game-engine, topic/architecture]
status: active
---

# Setup: from a fresh Mac to a building project

> **Context**: Every step, in order, with what was checked. Up: [Blackfrost](index.md).

The new engine has no code yet, so no engine project builds. Steps 1 to 3 end with a building C++ project from the dotfiles template; step 4 starts the engine repository.

**Checked on 2026-12-27** on this Mac (macOS 27.3), already set up; install commands not run on a fresh Mac.

## Get the two folders

Neither dotfiles nor this vault has a Git remote, so copy both from the old Mac or a backup:

```text
~/Desktop/tools-and-softwares/dotfiles
~/Desktop/second-brain
```

## Install the tools

1. Install the Apple command line tools, which bring Clang and Git, then [Homebrew](https://brew.sh).

```bash
xcode-select --install
```

2. Install what the template and the engine need.

```bash
brew install python cmake ninja ccache llvm clang-format sdl3 tracy
```

The engine needs Emscripten 7.0.5 exactly and Homebrew installs the newest, so use [emsdk](https://github.com/emscripten-core/emsdk):

```bash
gh repo clone emscripten-core/emsdk ~/emsdk
```

```bash
~/emsdk/emsdk install 7.0.5
```

```bash
~/emsdk/emsdk activate 7.0.5
```

Run this in each new shell that builds for the web, or add it to your shell profile:

```bash
source ~/emsdk/emsdk_env.sh
```

3. The engine needs the shader tools only from step 3 of the build plan. [Shader tools](build/libraries.md#shader-tools) pins glslang 16.7.0 and naga 31.0.1; naga installs with Rust's `cargo`.

```bash
brew install glslang rust
brew pin glslang
cargo install naga-cli --version 31.0.1 --locked
```

Homebrew's Rust does not put `cargo`'s programs on `PATH`. Add this line to your shell profile:

```bash
export PATH="$HOME/.cargo/bin:$PATH"
```

`make` in the dotfiles folder installs its `Brewfile` and links your settings. The `Brewfile` has no glslang and no Rust, so run step 3 as well.

## Check the versions

```bash
clang --version
cmake --version
python3 --version
emcc --version
ninja --version
glslangValidator --version
naga --version
```

| Tool | Needed | Found on this Mac |
|---|---|---|
| Apple clang | 21 or newer | 21.0.0 |
| CMake | 3.28 or newer | 4.5.2 |
| Python | 3.10 or newer, with `tarfile.data_filter` (3.10.12 or later on 3.10) | 3.10.15, through pyenv |
| Emscripten | 7.0.5 exactly | 7.0.5-git |
| Ninja, ccache | the template | 1.13.2, 4.14.4 |
| glslang, naga | 16.7.0, 31.0.1 | 16.7.0, 31.0.1 |
| SDL3, llvm (Homebrew) | the template | 3.4.22, 23.1.8 |

The Emscripten found here came from Homebrew; the engine's `doctor` accepts its `7.0.5-git`. `clang-tidy` is not on `PATH`: it is at `/opt/homebrew/opt/llvm/bin/clang-tidy`. `glslang` is not pinned on this Mac yet.

## The C++ template builds today

```bash
cd ~/Desktop/tools-and-softwares/dotfiles
scripts/new-cpp.sh ~/Desktop/products/my-game
cd ~/Desktop/products/my-game
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
./build/debug/my-game
```

The name must be kebab-case. All but the last command ran on 2026-12-27 in a temporary folder (3 of 3 tests passed); the window and `web` preset were not tried. The first web build downloads Emscripten's SDL3 port. The project's `docs/Setup.md` covers presets, Cursor and debugging.

> [!IMPORTANT]
> The template is **C++23**. The engine is C++20. See [why they differ and what moving would take](research/stack.md#c20-here-c23-in-the-dotfiles-template).

Other differences: the template is one small SDL3 game with `include/core/` and `APP_` macros. The engine has `include/engine/<module>/`, `ENGINE_` macros, its own presets and `engine.py`. Whether the engine borrows from the template is not decided.

## Create the engine repository

1. Create `~/Desktop/products/gameEngine` as a new Git repository on branch `develop`. The old trial stays as a reference and is not copied over.
2. Copy the rule kit and the design notes. Run this from the new repository's root, with `<notes>` as this folder's path in the vault:

```bash
mkdir -p .claude/rules .cursor/rules docs/design/rules
cp <notes>/rules/claude-rules/CLAUDE.md .claude/CLAUDE.md
cp <notes>/rules/claude-rules/rules/*.md .claude/rules/
rm .claude/rules/index.md
cp <notes>/rules/cursor-rules/*.mdc .cursor/rules/
cp -R <notes>/index.md <notes>/start-here.md <notes>/setup.md <notes>/overview.md <notes>/decisions.md <notes>/architecture <notes>/lld <notes>/subsystems <notes>/build <notes>/plan <notes>/research docs/design/
cp <notes>/rules/cpp-rules.md docs/design/rules/
```

3. `history/` and the rule kits are left out, so links to them from `docs/design/` are dead; read them in the vault. Where `build-and-ship.md` or `architecture/hld.md` describes the old trial, the build plan wins.
4. Point the rule links at the copied notes:

```bash
sed -i '' 's#](\.\./\.\./\.\./#](../../docs/design/#g; s#](\.\./\.\./cpp-rules\.md#](../../docs/design/rules/cpp-rules.md#g' .claude/rules/*.md
```

```bash
sed -i '' 's#](\.\./\.\./#](../../docs/design/#g; s#](\.\./cpp-rules\.md#](../../docs/design/rules/cpp-rules.md#g; s#](\.\./claude-rules/CLAUDE\.md#](../../.claude/CLAUDE.md#g' .cursor/rules/*.mdc
```

```bash
sed -i '' 's#](\.\./\.\./#](../docs/design/#g' .claude/CLAUDE.md
```

5. Copy the logo, splash pieces and app icons. The naming check refuses a folder called `app-icons`, so it is renamed:

```bash
cp -R <notes>/assets .
mv assets/app-icons assets/appIcons
rm assets/README.txt
```

```bash
sed -i '' 's#](assets/appIcons/#](assets/appIcons/#g; s#](assets/#](../../assets/#g' docs/design/overview.md
sed -i '' 's#](\.\./assets/#](../../../assets/#g' docs/design/lld/app.md
```

6. Run step 0 of the [build plan](plan/build-plan.md#step-0-skeleton-and-checks).

**A game project** needs the same kit: run steps 2 and 4 from its root (`engine.py new <name>` will, once it exists).

The repository location is a default you have not confirmed; change it before step 0.

## Build the engine

Nothing to build yet. [Step 0](plan/build-plan.md#step-0-skeleton-and-checks) writes `tools/engine.py`, the CMake files and the first test. When it is written, these are its checks:

```bash
python3 tools/engine.py doctor
python3 tools/engine.py fetch
python3 tools/engine.py test --kind development
```

None has been run. Before a hand web build, run `export EMSCRIPTEN_ROOT="$(em-config EMSCRIPTEN_ROOT)"`. For the old trial, see [set up and build the trial](build/build-and-ship.md#set-up-and-build-the-trial).
