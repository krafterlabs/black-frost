---
description: File layout, module boundaries, size limits and naming.
paths:
  - "engine/**/*.{h,cpp}"
  - "editor/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "tools/**/*.{h,cpp}"
  - "tests/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
  - "**/CMakeLists.txt"
  - "cmake/**"
  - "**/README.md"
  - "**/*.py"
  - "**/*.hlsl"
---

# Files and Naming

## Files and modules

**Governs:** `engine/`, `editor/`, `player/`, `tools/`, `tests/`, `samples/`, `cmake/` and a game's `src/`.

Design: [layout](../../../docs/design/architecture/layout.md).

### Must

| # | Rule | Checked by |
|---|---|---|
| 1 | Put a module in `engine/foundation/`, `engine/systems/` or `engine/framework/`, one folder each | configure |
| 2 | Put a header other modules use in `include/engine/<module>/`; everything else in `src/` | compiler |
| 3 | Put a unit test in the module's `tests/`, a benchmark in its `bench/`, a cross-module test in the top `tests/` | review |
| 4 | Name a header `.h`, start it with `#pragma once` and keep one main class in it | review |
| 5 | Include what you use, in the order: own header, engine, third-party, standard library | header build |
| 6 | Keep a header to the contract: declarations, types and constants. Put every body in a `.cpp`, except templates and functions that must be `constexpr` | review |
| 7 | Give each module a `cmake/modules/<module>.cmake` that names its sources, and a `README.md` with job, public types and threading rule | review |

### Never

| # | Rule | Checked by |
|---|---|---|
| 1 | No `utils`, `common`, `misc` or `helpers` file or folder, except `shaders/common/`: name the job | `engine.py check` |
| 2 | No `using namespace` in a header, and no third-party include except GLM in a public header | `engine.py check` |
| 3 | No include of another module's `src/` | compiler |
| 4 | No game code under `engine/` | review |
| 5 | No new module unless it has its own dependencies or its own owner; otherwise add a folder | review |
| 6 | No `CMakeLists.txt` except the root one, and no `.cmake` file outside `cmake/`; `samples/*/` and the game template are game projects with their own | `engine.py check` |

Good: `engine/systems/scene/src/serialise/SceneReader.cpp`. Bad: `engine/utils/scene_helpers.cpp`.

### Includes and dependencies

| What | Form |
|---|---|
| A public header, from anywhere | `#include <engine/renderer/Renderer.h>` |
| A private header, inside its module | the path from `src/`: `#include "graph/PassList.h"` |
| Another module | name it in `DEPENDS`, with a row in `cmake/moduleRules.cmake`; never a relative path into it |
| A third-party library | `PRIVATE_DEPENDS`, included only in `.cpp` and private headers; GLM may also be public |

How folders and targets link: [layout](../../../docs/design/architecture/layout.md#how-folders-and-targets-link).

### Inside a module

| What | Where |
|---|---|
| Enums and plain structs that other files use | `include/engine/<module>/Types.h` |
| Constants, when more than a couple | `Constants.h`; the maximums stay in [`Limits.h`](../../../docs/design/subsystems/memory-and-limits.md#which-container) |
| A main class | its own header and source, named after it: one main class per header |
| Macros, all `ENGINE_` prefixed | their own header, `Macros.h` or `<Subject>Macros.h`, with nothing else in it |
| Compiler platform macros such as `_WIN32`, `__APPLE__`, `__EMSCRIPTEN__` | read only in `platform`, which exposes `enum class OperatingSystem` and the constant `OPERATING_SYSTEM` |

Never add an empty or one-line file just to fill this pattern. A type or a constant that one class uses, or one or two constants, stays in that class's header.

### Size limits

| Thing | Aim | Hard limit | Checked by |
|---|---|---|---|
| File | 300 lines | 500 | limits test |
| Header | 150 lines | 300 | review |
| Function | 40 lines | 80 | limits test |
| Parameters | 3 | 5, then use a struct | review |
| Nesting | 2 levels | 4 | review |
| Public methods of a class | 10 | 20 | review |

At a limit, split by job, never into `part-2`. A generated file is exempt and says so on its first line.

## Naming

**Governs:** every C++, Python, shader and CMake file, and folder names, in the engine and game repositories.

Design: [cpp rules](../../../docs/design/rules/cpp-rules.md).

### Forms

| Thing | Must be | Good | Bad |
|---|---|---|---|
| C++ and shader file | `PascalCase`; header `.h` and source `.cpp` named after the main type | `PackReader.cpp` | `pack-reader.cpp` |
| Python file, folder | `snake_case` | `engine_cli` | `engine-cli` |
| Folder, `.cmake` file | `camelCase`, starting lower case | `shaderCompiler`, `engineModule.cmake` | `ShaderCompiler`, `engine-module.cmake` |
| Other file | `kebab-case` | `phone-budgets.json` | `phoneBudgets.json` |
| Class, struct, enum, type alias, concept, template parameter, enum value | `PascalCase` | `PackReader`, `BlobType::Mesh` | `pack_reader`, `BLOB_MESH` |
| Function, method | `PascalCase` | `FindEntry` | `findEntry` |
| Class and struct member | `PascalCase` | `Entries` | `m_entries`, `entries_`, `s_nextId` |
| Local, parameter | `camelCase` | `entryCount` | `EntryCount` |
| Constant, at namespace or class scope | `UPPER_CASE` | `MAX_VIEWS` | `kMaxViews` |
| Static data member | `UPPER_CASE` if constant; a mutable one is a global, so not allowed | `MAX_LINES` | `s_count` |
| `const` or `constexpr` inside a function | `camelCase`, as a local | `lineCount` | `LINE_COUNT` |
| CMake function, target | `snake_case`; target `engine_<module>`, alias `engine::<module>` | `engine_add_module`, `engine::physics` | `Engine::Physics` |
| CMake variable, option | `ENGINE_` upper case | `ENGINE_KIND` | `EngineKind` |
| Test file | the type, then `Test.cpp` | `PackReaderTest.cpp` | `test_pack.cpp` |
| Namespace | lower case: `engine::<module>`; `core`'s everyday types and the `math` types in `engine` | `engine::assets`, `engine::Result` | `AssetNS` |
| Macro | `ENGINE_` upper case | `ENGINE_VERIFY` | `Verify` |

Every folder starts lower case and uses `camelCase` for more than one word: `core`, `webGpu`, `shaderCompiler`, `thirdParty`. Include paths follow: `<engine/core/base/Types.h>`. Python folders stay `snake_case`. `main.cpp`, `CMakeLists.txt`, `CMakePresets.json`, `README.md`, `.claude` and `engine.py` keep the names their tools need.

The identifier rows are for C++ and shaders; Python names follow PEP 8. A name the language or a library requires keeps its form: `begin`, `end`, `main`, `operator`, SDL names. A local `const` is a local.

### Meaning

| Must | Never |
|---|---|
| name a type with a noun and a function with a verb: `LoadPack` | a function named `Pack` that loads |
| make a boolean a question: `IsReady`, `HasAlpha`, `canResize` | `Ready`, `flag` |
| give a member a name no type or method beside it has: `ViewCamera`, `DenseValues` beside `Values()` | `Camera Camera` |
| end a count in `Count`, an index in `Index`; use a plural for a collection | `num`, `idx2` |
| put the unit in the name when the type does not: `timeoutMs`, `SizeBytes` | `timeout`, `size2` |
| use `Create` and `Destroy` for handles, `Load` and `Unload` for data, `Find` if it may fail | a `Get` that may return nothing |
| use one word for one idea: always `Handle` | `Ref` or `Pointer` for the same thing |

Abbreviations allowed: `id`, `gpu`, `ui`, `min`, `max`, and `i`, `j` in short loops. No type in a name, and no `Manager`, `Helper` or `Data` unless nothing more exact exists. `clang-tidy` checks forms once the build runs it; meaning is reviewed.
