---
description: Where files go, header contents and size limits; use when adding or moving C++ files or modules.
paths:
  - "engine/**/*.{h,cpp}"
  - "editor/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "tools/**/*.{h,cpp}"
  - "tests/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
  - "**/README.md"
---

# Files and Modules

> **Context**: Where a file goes, what a header may hold and how big things may be. Part of the [engine rules](engine.md).

**Governs:** `engine/`, `editor/`, `player/`, `tools/`, `tests/`, `samples/`, a game's `src/` and module READMEs.

**Does not govern:** build declarations ([CMake](cmake.md)), names ([naming](naming.md)), class layout ([classes and functions](classes-and-functions.md)).

## Folder layout

One shape for every module.

```text
engine/<layer>/<module>/
  README.md                  job, public types, threading rule
  include/engine/<module>/   public headers; Limits.h for maximums
  src/                       .cpp files and private .h files
  tests/                     unit tests and fixtures/
  bench/                     only for measured hot code
```

## Short answer

1. Public headers in `include/engine/<module>/`, everything else in `src/`.
2. A header holds the contract; bodies go in `.cpp`.
3. Include another module only if it is in `DEPENDS`.
4. No `utils`, `common`, `misc` or `helpers`.
5. 500 lines a file and 80 lines a function at most.

## Rules

### FIL-01 · MUST put a module in one folder under its layer

The layers are `engine/foundation/`, `engine/systems/` and `engine/framework/`.

**Why:** the configure step ranks layers by folder, so a module in the wrong one may depend upwards unnoticed.

```text
engine/renderer/                    Bad: no layer
engine/systems/renderer/            Good
```

**Checked by:** CMake configure (not built). **Source:** [layout](../../../docs/design/architecture/layout.md)

### FIL-02 · MUST put a header other modules use in `include/engine/<module>/`

**Why:** only `include/` is exported, so the compiler enforces the public surface.

```cpp
#include "../../renderer/src/graph/PassList.h"   // Bad: another module's inside
#include <engine/renderer/Renderer.h>            // Good
```

**Checked by:** compiler. **Source:** [layout](../../../docs/design/architecture/layout.md#every-module-has-one-shape)

### FIL-03 · MUST keep a header to the contract

Declarations, types and constants. Bodies go in `.cpp`, except templates and functions that must be `constexpr`.

**Why:** a reader includes the header to learn the contract, and a body there recompiles every user when it changes.

```cpp
// Bad: in the .h
u32 Count() const {
    return Used;
}
u32 Count() const;                   // Good: body in the .cpp
```

**Checked by:** review. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#decision-h-headers-that-hold-only-the-contract)

### FIL-04 · MUST start a header with `#pragma once` and include what it uses

**Why:** a header that compiles only because someone else included the type first breaks when that include moves.

```cpp
// Bad: uses std::span, includes nothing
#pragma once
void Upload(std::span<const std::byte> bytes);

// Good
#pragma once
#include <cstddef>
#include <span>
void Upload(std::span<const std::byte> bytes);
```

**Checked by:** header verification (`VERIFY_INTERFACE_HEADER_SETS`, not built). **Source:** [build system](../../../docs/design/build/build-system.md#how-you-know-a-build-is-right)

### FIL-05 · SHOULD order includes: own header, engine, third-party, standard library

**Why:** the own header first proves it compiles alone.

```cpp
#include <engine/assets/AssetScope.h>
#include <engine/core/base/Types.h>

#include <vector>
```

**Checked by:** review.

### FIL-06 · MUST NOT expose a third-party header except GLM in a public header

Include it in a `.cpp` or a private header, behind an engine type.

**Why:** the library becomes part of every game's build and cannot be replaced.

```cpp
#include <box2d/box2d.h>     // Bad: in include/engine/physics/World2d.h
struct Impl;                 // Good: World2d holds std::unique_ptr<Impl>
```

**Checked by:** `engine.py check` headers rule (not built). **Source:** [layout](../../../docs/design/architecture/layout.md#every-module-has-one-shape)

### FIL-07 · MUST NOT write `using namespace` in a header

**Why:** it changes name lookup in every file that includes it.

```cpp
using namespace engine::renderer;                 // Bad
void Draw(const engine::renderer::Sprite& sprite);     // Good
```

**Checked by:** `engine.py check` headers rule (not built). **Source:** [check rules](../../../docs/design/build/safety-and-testing.md#rules-from-step-1), [^1]

### FIL-08 · MUST name a file or folder after its job

Never `utils`, `common`, `misc` or `helpers`. `shaders/common/` is the one exception.

**Why:** a junk drawer collects unrelated code that everything then depends on.

```text
engine/utils/scene_helpers.cpp                          Bad
engine/systems/scene/src/serialise/SceneReader.cpp      Good
```

**Checked by:** `engine.py check` job-names rule (not built). **Source:** [check rules](../../../docs/design/build/safety-and-testing.md#rules-from-step-1)

### FIL-09 · SHOULD add a module only when it has its own dependencies or owner

Otherwise add a folder, at the third related file.

**Why:** a module costs a CMake file, a table row and a boundary to keep.

**Checked by:** review. **Source:** [layout](../../../docs/design/architecture/layout.md#decision-depth-follows-change-not-tidiness)

### FIL-10 · MUST give a module a `README.md` with its job, public types and threading rule

**Why:** the next agent otherwise reads every source file to learn what the module is for.

**Checked by:** review. **Source:** [layout](../../../docs/design/architecture/layout.md#every-module-has-one-shape)

### FIL-11 · MUST NOT put game code under `engine/`

**Why:** the next game inherits rules it cannot remove.

```cpp
struct CoinComponent {   // Bad in engine/systems/scene; Good in myGame/src/components
public:
    u32 Value = 1;
};
```

**Checked by:** review. **Source:** [HLD decision](../../../docs/design/architecture/02-assets-and-content-tools.md#decision-games-are-separate-projects)

### FIL-12 · MUST keep files and functions inside the size limits

| Thing | Aim | Limit | Checked by |
|---|---|---|---|
| File | 300 lines | 500 | `engine.py check` (not built) |
| Header | 150 lines | 300 | review |
| Function | 40 lines | 80 | `engine.py check` (not built) |
| Parameters | 3 | 5, then a struct | review |
| Nesting | 2 | 4 | review |
| Public methods | 10 | 20 | review |

**Why:** past these, review misses faults. Split by job, never into `part-2`.

```cpp
void Draw(TextureHandle texture, f32 left, f32 top, f32 width, f32 height, f32 angle, Color tint);   // Bad
void Draw(const Sprite& sprite);                                                  // Good
```

**Source:** [check rules](../../../docs/design/build/safety-and-testing.md#rules-from-step-1)

### Includes and dependencies

| What | Form |
|---|---|
| Public header, from anywhere | `#include <engine/renderer/Renderer.h>` |
| Private header, inside its module | the path from `src/`: `#include "graph/PassList.h"` |
| Another module | name it in `DEPENDS`; see [CMake](cmake.md) |
| Third-party library | `PRIVATE_DEPENDS`; GLM may be public |

### Inside a module

| Inside a module | Goes in |
|---|---|
| Enums and plain structs other files use | `include/engine/<module>/Types.h` |
| More than a couple of constants | `Constants.h`; maximums in `Limits.h` |
| Macros, all `ENGINE_` prefixed | `Macros.h` or `<Subject>Macros.h`, alone |
| Compiler platform macros such as `__APPLE__` | read only in `platform` |

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| FIL-08 | `shaders/common/` | nothing |
| FIL-12 | a generated file | a first line saying it is generated |

## Checklist

- [ ] Every new file is in the right folder and named by job.
- [ ] Each new public header compiles alone.
- [ ] The README lists new public types.

```bash
python3 tools/engine.py check
```

Not built yet; until then, review against this file and say so.

## References

- [Folder and file layout](../../../docs/design/architecture/layout.md)
- [Safety, testing and checks](../../../docs/design/build/safety-and-testing.md)
- Siblings: [CMake](cmake.md), [naming](naming.md), [documentation](../documentation.md)

## Footnotes

[^1]: [C++ Core Guidelines SF.6](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rs-using)
