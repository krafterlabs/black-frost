---
description: Names of files, folders and identifiers; use when creating or renaming anything in C++, HLSL, Python or CMake.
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
  - "CMakeLists.txt"
  - "**/*.cmake"
---

# Naming

> **Context**: How to name files, folders and identifiers. Part of the [engine rules](engine.md).

**Governs:** every C++, shader, Python and CMake file and every folder, in the engine and game repositories.

**Does not govern:** where a file goes ([files and modules](files-and-modules.md)).

## Short answer

1. `PascalCase` types, functions, members and C++ files.
2. `camelCase` locals and folders.
3. `UPPER_CASE` constants; no `m_`, `s_`, `k` or trailing `_`.
4. A boolean reads as a question.
5. One word for one idea.

## Rules

### NAM-01 · MUST name a C++ or shader file `PascalCase`, after its main type

**Why:** a wrong case builds on macOS and fails on a case-sensitive disk.

```text
pack-reader.cpp      Bad
PackReader.cpp       Good
```

**Checked by:** `engine.py check` names rule (not built). **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#decision-pascalcase-c-files-and-module-folders)

### NAM-02 · MUST name a folder and a `.cmake` file `camelCase`

Python files and folders are `snake_case`; other files are `kebab-case`.

**Why:** include paths and module names follow the folder, and Python cannot import a hyphen.

```text
tools/shader-compiler/       Bad
tools/shaderCompiler/        Good
tools/build/engine_cli/      Good: Python
```

**Checked by:** `engine.py check` names rule (not built). **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#decision-camelcase-folders)

### NAM-03 · MUST write types, concepts, enum values, template parameters, functions and members in `PascalCase`

**Why:** one form means a reader never checks which style a module chose.

```cpp
class pack_reader {   // Bad
public:
    void find_entry();
private:
    u32 m_entryCount = 0;
};

class PackReader {   // Good
public:
    void FindEntry();
private:
    u32 EntryCount = 0;
};
```

**Checked by:** `readability-identifier-naming` (not wired in). **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#decision-pascalcase-names-no-prefixes)

### NAM-04 · MUST write locals and parameters in `camelCase`

A `const` inside a function is a local.

**Why:** case then separates a local from a member at a glance.

```cpp
u32 EntryCount = 0;          // Bad: reads as a member
const u32 entryCount = 0;    // Good
```

**Checked by:** `readability-identifier-naming`. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#decision-pascalcase-names-no-prefixes)

### NAM-05 · MUST write a namespace or class constant in `UPPER_CASE`

**Why:** a constant is then never mistaken for a value that can change.

```cpp
constexpr u32 kMaxViews = 4;     // Bad
constexpr u32 MAX_VIEWS = 4;     // Good
```

**Checked by:** `readability-identifier-naming`. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#decision-pascalcase-names-no-prefixes)

### NAM-06 · MUST write a namespace as `engine::<module>` in lower case

`core`'s everyday types and the `math` types sit in `engine`.

```cpp
namespace AssetNS {}           // Bad
namespace engine::assets {}    // Good
```

**Why:** the namespace then says which module to depend on.

**Checked by:** review. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md)

### NAM-07 · MUST prefix a macro `ENGINE_` and write it in upper case

**Why:** macros ignore scope, so an unprefixed one can rewrite a library's code.

```cpp
#define VERIFY(x) ...          // Bad
#define ENGINE_VERIFY(x) ...   // Good
```

**Checked by:** review. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#macros), [^1]

### NAM-08 · MUST write CMake functions and targets `snake_case`, and variables `ENGINE_` upper case

**Why:** `engine_add_module` checks names it can predict.

```cmake
add_library(PhysicsLib STATIC ${sources})                 # Bad
engine_add_module(physics LAYER systems SOURCES ${sources})   # Good: target engine_physics
```

**Checked by:** configure (not built). **Source:** [build system](../../../docs/design/build/build-system.md#cmake-files)

### NAM-09 · MUST name a boolean as a question

```cpp
bool Ready = false;     // Bad
bool IsReady = false;   // Good
```

**Why:** `if (Ready)` does not say whether it asks or commands.

**Checked by:** review.

### NAM-10 · SHOULD name a type with a noun and a function with a verb

`Create` and `Destroy` for handles, `Load` and `Unload` for data, `Find` when it may return nothing.

**Why:** a `Get` that can return nothing gets used without a check.

```cpp
Transform* GetTransform(EntityId id);    // Bad
Transform* FindTransform(EntityId id);   // Good
```

**Checked by:** review.

### NAM-11 · SHOULD put the unit in a name when the type does not

```cpp
u32 timeout = 500;       // Bad: seconds or milliseconds?
u32 timeoutMs = 500;     // Good
```

**Why:** a unit mistake compiles and shows only at run time.

**Checked by:** review.

### NAM-12 · SHOULD NOT abbreviate or use vague suffixes

Allowed short forms: `id`, `gpu`, `ui`, `min`, `max`, and `i`, `j` in short loops. No `Manager`, `Helper` or `Data` where a more exact word exists. `AssetManager` is a designed name and stays.

```cpp
u32 num = 0;          // Bad
u32 bodyCount = 0;    // Good
```

**Why:** a name is read many more times than it is typed.

**Checked by:** review. **Source:** [components](../../../docs/design/architecture/components.md#main-classes)

### NAM-13 · SHOULD name every variable, parameter and function for what it holds or does, in full words

**Why:** a reader understands the line without searching for where the name was set.

```cpp
for (const Enemy& e : enemies) {                     // Bad
}

for (const Enemy& enemy : enemies) {                 // Good
}

void Resize(u32 w, u32 h);                           // Bad
void Resize(u32 widthPixels, u32 heightPixels);      // Good
```

**Checked by:** review.

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| NAM-01, NAM-02 | `main.cpp`, `CMakeLists.txt`, `CMakePresets.json`, `README.md`, `CLAUDE.md`, `AGENTS.md`, `__init__.py`, `__main__.py`, anything starting with `.`, a game's `assetsSrc/` | nothing |
| NAM-03 | a name the language or a library requires: `begin`, `end`, `operator`, SDL names | nothing |

Python identifiers follow PEP 8.

## Checklist

- [ ] New files, folders and identifiers match the table above.

```bash
python3 tools/engine.py check
```

Not built yet; until then review by hand and say so.

## References

- [C++ coding rules](../../../docs/design/rules/cpp-rules.md)
- [Check rules](../../../docs/design/build/safety-and-testing.md#rules-from-step-1)
- Siblings: [files and modules](files-and-modules.md), [classes and functions](classes-and-functions.md)

## Footnotes

[^1]: [C++ Core Guidelines: source files and macros, NL](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
