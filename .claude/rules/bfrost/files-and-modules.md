---
description: Where files go, header contents and size limits; use when adding or moving C++ files or modules.
paths:
  - "source/engine/**/*.{h,cpp}"
  - "source/adapters/**/*.{h,cpp}"
  - "source/editor/**/*.{h,cpp}"
  - "source/runtime/**/*.{h,cpp}"
  - "source/tooling/**/*.{h,cpp}"
  - "tests/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "games/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
---

# Files and Modules

Where a file goes, what a header may hold and how big things may be. Part of the [engine rules](bfrost.md).

**Does not govern:** build declarations ([CMake](cmake.md)), names ([naming](naming.md)), class layout ([classes and functions](cpp.md#classes-and-functions)).

Design: [Folder and file layout](../../../docs/design/build/layout.md), [Safety, testing and checks](../../../docs/design/build/safety-and-testing.md).

## Folder layout

One shape for every module.

```text
source/engine/<layer>/<module>/
  include/<module>/   public headers
  src/                       .cpp files and private .h files
  bench/                     only for measured hot code
```

## Rules

- **FIL-01 · MUST** put a module in one folder under its layer; the `application` module is the `source/engine/application/` folder itself. The layers are `source/engine/core/`, `source/engine/systems/` and `source/engine/application/`. A module in the wrong one may depend upwards unnoticed. *Check: CMake configure and the `bfrost_layer_*` tests.*
- **FIL-02 · MUST** put a header that code outside its folder needs in `include/<module>/`. A header that only its folder and that folder's tests share stays in `src/`, next to the `.cpp` files. Only `include/` is exported, so the compiler enforces the public surface. *Check: compiler.*
- **FIL-03 · MUST** keep a header to the contract. Declarations, types and constants. Bodies go in `.cpp`, except templates and functions that must be `constexpr`. A reader includes the header to learn the contract, and a body there recompiles every user when it changes.
- **FIL-04 · MUST** start a header with `#pragma once` and include what it uses. A header that compiles only because someone else included the type first breaks when that include moves. *Check: header verification on every build.*
- **FIL-05 · SHOULD** order includes: own header, engine, third-party, standard library. The own header first proves it compiles alone.
- **FIL-06 · MUST NOT** expose a third-party header except GLM in a public header. Include it in a `.cpp` or a private header, behind an engine type. The library becomes part of every game's build and cannot be replaced. *Check: `tools/rules.py` for `<.../...>` and `.h` includes; review.*
- **FIL-16 · MUST NOT** include an adapter or its library, or name `bfrost::raylib`, outside `source/adapters/` and the adapter's own tests. The engine declares what an adapter defines, and CMake chooses it at link time ([decision 116](../../../docs/design/build/layout.md#decision-the-runtime-and-games-call-only-the-engine-and-cmake-chooses-the-adapter)). Changing library then touches one folder. *Check: `tools/rules.py`.*
- **FIL-07 · MUST NOT** write `using namespace` in a header. It changes name lookup in every file that includes it. *Check: `tools/rules.py`.*
- **FIL-08 · MUST** name a file or folder after its job. Never `utils`, `common`, `misc` or `helpers`. `shaders/common/` is the one exception. A junk drawer collects unrelated code that everything then depends on. *Check: `tools/rules.py`.*
- **FIL-09 · SHOULD** add a module only when it has its own dependencies or owner. Otherwise add a folder, at the third related file. A module costs a CMake file, a table row and a boundary to keep.
- **FIL-10 · MUST** put a module's job, public types and threading rule in its design note under `docs/design/modules/`. The only `README.md` is the one at the root. Scattered ones drift from the design notes.
- **FIL-11 · MUST NOT** put game code under `source/engine/`. The next game inherits rules it cannot remove.
- **FIL-15 · MUST NOT** put one game's look or words into an engine interface, such as its sky or water. The engine offers meshes, shaders and flat drawing; the game chooses. The next game otherwise inherits this one. *Check: review.*
- **FIL-17 · MUST** keep `source/runtime/` to start-up, settings and the splash; the frame loop stays in `application` ([decision 115](../../../docs/design/modules/app.md#decision-the-runtime-adds-the-splash-in-release-and-dist)). A second place for engine work splits it. *Check: review.*
- **FIL-18 · MUST** let a game call only the engine calls [app lists](../../../docs/design/modules/app.md#decision-a-game-calls-only-the-engine-calls-listed-here) ([decision 117](../../../docs/design/modules/app.md#decision-a-game-calls-only-the-engine-calls-listed-here)). Not all are built. *Check: review.*
- **FIL-12 · MUST** keep files and functions inside the size limits. Past these, review misses faults. Split by job, never into `part-2`.

  | Thing | Aim | Limit | Checked by |
  |---|---|---|---|
  | File | 300 lines | 500 | `tools/rules.py` |
  | Header | 150 lines | 300 | review |
  | Function | 40 lines | 80 | `tools/rules.py`, approximate |
  | Parameters | 3 | 5, then a struct | review |
  | Nesting | 2 | 4 | review |
  | Public methods | 10 | 20 | review |

### Includes and dependencies

| What | Form |
|---|---|
| Public header, from anywhere | `#include <renderer/renderer.h>` |
| Private header, inside its module | the path from `src/`: `#include "graph/passList.h"` |
| Another module | name it in `DEPENDS`; see [CMake](cmake.md) |
| Third-party library | `PRIVATE_DEPENDS`; GLM may be public |

### Inside a module

| Inside a module | Goes in |
|---|---|
| Enums and plain structs other files use | `include/<module>/types.h` |
| More than a couple of constants | `constants.h` |
| Macros, all `BFROST_` prefixed | `macros.h` or `<subject>macros.h`, alone |
| Compiler platform macros such as `__APPLE__` | read only in `platform` |

## Macros and platform code

| What | Where it lives |
|---|---|
| a macro | `macros.h` or `<subject>macros.h` in the module that owns it, such as `base/assertMacros.h`; the early return (`error/macros.h`) is not built |
| which macros may exist | [types and containers](cpp.md#types-and-containers), TYP-18 |
| compiler platform macros (`_WIN32`, `__APPLE__`, `__EMSCRIPTEN__`) | `platform` only |
| code for one operating system | `platform`'s `src/web/` or `src/desktop/`, or an adapter's `source/adapters/<library>/src/<desktop or web>/`; an `openGl` adapter is designed, not built |
| code with no window | `platform`'s `src/headless/`, chosen at run time (not built) |

- **FIL-13 · MUST NOT** test a compiler platform macro outside `platform`. Use its `OPERATING_SYSTEM` constant with `if constexpr`, so every branch is still compiled and checked.

  ```cpp
  #ifdef __EMSCRIPTEN__                                        // Bad: outside platform
  if constexpr (platform::OPERATING_SYSTEM == platform::OperatingSystem::Web) {   // Good
  ```

  `OPERATING_SYSTEM` is not built, and its value names are not designed.

- **FIL-14 · MUST** give code that differs by platform its own source file in a platform folder, and let CMake choose it. A file full of `#ifdef` blocks is never compiled whole on any one machine.

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| FIL-08 | `shaders/common/` | nothing |
| FIL-12 | a generated file | a first line saying it is generated |
