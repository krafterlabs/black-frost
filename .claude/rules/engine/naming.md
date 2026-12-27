---
date: 2026-12-27
tags: [type/reference, topic/game-engine, topic/architecture]
status: active
paths:
  - "engine/**/*.{h,cpp}"
  - "editor/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "tools/**/*.{h,cpp}"
  - "tests/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
  - "**/*.py"
  - "**/*.hlsl"
  - "**/CMakeLists.txt"
  - "cmake/**"
---

# Naming

> **Context**: How to name every thing. Part of the [engine rules](engine.md).

**Governs:** every C++, Python, shader and CMake file, and folder names, in the engine and game repositories.

## Where

| | Here, in the vault | In the engine repository |
|---|---|---|
| This rule | `rules/claude-rules/rules/naming.md` | `.claude/rules/naming.md` |
| Design behind it | [cpp rules](../../../docs/design/rules/cpp-rules.md) | `docs/design/rules/cpp-rules.md` |

## Forms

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

## Meaning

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
