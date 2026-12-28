---
title: "Coding Conventions"
description: "One page of how Blackfrost code is written, for a developer to read and sign off."
updatedAt: 2026-12-28
---

# Coding Conventions

> **Context**: One page for a developer to read and sign off. The reasons and examples are in the rule files; where this page and [the C++ coding rules](design/rules/cpp-rules.md) differ, the rules win.

## Language

C++20 with Clang. No exceptions, no RTTI. CMake 3.28. HLSL shaders. Python 3 for tools.

## Names

| Thing | Form | Example |
|---|---|---|
| C++ and shader files | `PascalCase`, `.h` and `.cpp` | `PackReader.cpp` |
| Folders, `.cmake` files | `camelCase` | `shaderCompiler` |
| Python files and folders | `snake_case` | `engine_cli` |
| Types, functions, members, enum values | `PascalCase` | `FindEntry` |
| Locals, parameters | `camelCase` | `entryCount` |
| Constants | `UPPER_CASE` | `MAX_VIEWS` |
| Namespaces | `engine::<module>` | `engine::assets` |
| Macros | `ENGINE_` upper case | `ENGINE_VERIFY` |

No `m_`, `s_`, `k` or trailing underscore.

## Shape of the code

```cpp
#pragma once

#include <engine/core/base/Types.h>

namespace engine::audio {

class Mixer {
public:
    static constexpr u32 MAX_VOICES = 32;

    void Update();
    [[nodiscard]] u32 VoiceCount() const;

private:
    u32 Voices = 0;
};

}  // namespace engine::audio
```

- The header is the contract; bodies go in the `.cpp`.
- Public first, private last, data members at the very end.
- Initialise every variable where it is declared.
- Return `Result<T>` for anything that can fail.
- No raw `new` or `delete`. No `shared_ptr` in the engine.
- Every collection has a named maximum.
- Comments say why, never what.

## Be explicit

Readability comes before brevity.

| Write | Not |
|---|---|
| `public:` and `private:` in every class and struct | the language default |
| full descriptive names, such as `enemy` and `widthPixels` | `e`, `w` |
| one statement per line, braces on every `if`, `for` and `while` | packed one-liners |
| `: public Base` | `: Base` |
| `explicit` on single-argument constructors | implicit conversion |
| `override` on every override | silence |
| `[&total]` | `[&]` or `[=]` |
| the type, such as `u32 count` | `auto count`, unless the type is on the line |
| `PUBLIC`, `PRIVATE` or `INTERFACE` in CMake | a bare link |

## Folders

```text
engine/<layer>/<module>/
  README.md  include/engine/<module>/  src/  tests/  bench/
cmake/       every target; the one CMakeLists.txt is at the root
```

## Sizes

| Thing | Aim | Limit |
|---|---|---|
| File | 300 lines | 500 |
| Header | 150 lines | 300 |
| Function | 40 lines | 80 |
| Parameters | 3 | 5 |

## Git

Branch `<type>/<ticket>-<slug>`, Conventional Commit titles, squash merge after green CI.

## Not decided yet

| Question | Proposed default |
|---|---|
| `.clang-format` style (indent, line length) | 4 spaces, 120 columns |
| How HLSL `space` maps to a WebGPU bind group | settle with the first compiled shader |
| Spelling of warnings for `clang-cl` on Windows | settle when a Windows machine exists |

## Sign-off

| Developer | Date | Verdict |
|---|---|---|
| | | not signed off |
