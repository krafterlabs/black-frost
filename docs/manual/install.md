---
title: "Install the engine"
description: "From a clone or from a release archive, to an installed engine that builds games."
updatedAt: 2027-01-02
---

# Install the engine

You end with `bfrostTool` (makes, tests and packages games) and, from an archive, `bfrostEdit` (the editor). Next: [your first game](first-game.md).

Mac is the supported platform. Linux works for building, testing, running and the editor, but is unsupported. Windows is not built.

## 1. Tools

Python 3.9 or later, Git, Make and a network connection.

**Mac:** install the Xcode command line tools and [Homebrew](https://brew.sh). `make setup` installs the rest.

**Linux (Ubuntu 24.04):**

```bash
sudo apt-get update
sudo apt-get install clang llvm cmake ninja-build glslang-tools spirv-cross python3 git make \
  libgl1-mesa-dev libx11-dev libxcursor-dev libxi-dev libxinerama-dev libxrandr-dev
export CC=clang CXX=clang++
```

Put the `export` line in your shell profile: every build needs it. `llvm` provides `llvm-ar`, which `package` needs.

## 2a. From a clone

```bash
git clone https://github.com/krafterlabs/black-frost
cd black-frost
make setup
./bfrost install
build/sdk/bin/bfrostTool --version
```

`make setup` fetches the libraries and turns on the Git hooks. Warnings that a tool's version differs from the pinned one do not stop the build. `./bfrost install` builds all three [build kinds](assets-and-packaging.md#build-kinds) into `build/sdk/`; allow several minutes.

## 2b. From a release archive

There is **no published release yet**. Make an archive in a clone with `./bfrost archive`; it is written to `build/archive/` with a SHA-256 file. On the machine that will use it (same system and processor, with the tools of step 1):

```bash
tar -xzf blackfrost-0.1.0-linux-x86_64.tar.gz
cd blackfrost-0.1.0-linux-x86_64
./install.sh                                   # or ./install.sh <folder>
export PATH="$HOME/.local/share/blackfrost/0.1.0/bin:$PATH"
bfrostTool --version
```

`install.sh` never writes over an existing folder; remove the old one or name another. The name of a Mac archive has its own system and processor.
