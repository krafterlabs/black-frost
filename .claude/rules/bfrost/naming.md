---
description: Names of files, folders and identifiers; use when creating or renaming anything in C++, HLSL, Python or CMake.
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
  - "**/*.py"
  - "**/*.hlsl"
  - "CMakeLists.txt"
  - "**/*.cmake"
---

# Naming

How to name files, folders and identifiers. Part of the [engine rules](bfrost.md).

**Does not govern:** where a file goes ([files and modules](files-and-modules.md)).

Design: [coding conventions](../../../docs/coding-conventions.md), [Check rules](../../../docs/design/build/safety-and-testing.md#rules-from-step-1).

## Rules

- **NAM-01 · MUST** name a C++ or shader file `camelCase`, after its main type: `PackReader` lives in `packReader.h`. A wrong case builds on macOS and fails on a case-sensitive disk. *Check: `tools/rules.py` for the case; review for the type.*
- **NAM-02 · MUST** name a folder and a `.cmake` file `camelCase`. Python files and folders are `snake_case`; other files are `kebab-case`. Include paths and module names follow the folder, and Python cannot import a hyphen. *Check: `tools/rules.py`.*
- **NAM-03 · MUST** write types, concepts, enum values, template parameters, functions and members in `PascalCase`. One form means a reader never checks which style a module chose. *Check: `readability-identifier-naming`.*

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

- **NAM-04 · MUST** write locals and parameters in `camelCase`. A `const` inside a function is a local. Case then separates a local from a member at a glance. *Check: `readability-identifier-naming`.*
- **NAM-05 · MUST** write a namespace or class constant in `UPPER_CASE`. A constant is then never mistaken for a value that can change. *Check: `readability-identifier-naming`.*
- **NAM-06 · MUST** write a namespace as `bfrost::<module>` in lower case. `base`'s everyday types and the `math` types sit in `bfrost`. The namespace then says which module to depend on.
- **NAM-14 · MUST** put every free function, type and constant inside its module's namespace, never in the global one. A game uses its own namespace, not `bfrost`. Two modules can then use the same short name, and a call shows where it comes from.

  ```cpp
  float Clamp01(float value);                 // Bad: global

  namespace bfrost::audio {                   // Good
  f32 ClampGain(f32 gain);
  }  // namespace bfrost::audio
  ```

- **NAM-15 · MUST** put a helper used by one `.cpp` in an unnamed namespace in that file, not in a header. It cannot clash with another file's helper, and changing it rebuilds one file.

  ```cpp
  namespace bfrost::audio {
  namespace {
  bool IsSilent(f32 gain) { return gain <= 0.0F; }
  }  // namespace
  }  // namespace bfrost::audio
  ```

- **NAM-07 · MUST** prefix a macro `BFROST_` and write it in upper case. Macros ignore scope, so an unprefixed one can rewrite a library's code.
- **NAM-08 · MUST** write CMake functions and targets `snake_case`, and global variables `BFROST_` upper case; a variable local to a function is lower case (CMK-19). `bfrost_add_module` checks names it can predict. *Check: configure (not built).*
- **NAM-09 · MUST** name a boolean as a question. `if (Ready)` does not say whether it asks or commands.
- **NAM-10 · SHOULD** name a type with a noun and a function with a verb. `Create` and `Destroy` for handles, `Load` and `Unload` for data, `Find` when it may return nothing. A `Get` that can return nothing gets used without a check.
- **NAM-11 · SHOULD** put the unit in a name when the type does not. A unit mistake compiles and shows only at run time.
- **NAM-12 · SHOULD NOT** abbreviate or use vague suffixes. Allowed short forms: `id`, `gpu`, `ui`, `min`, `max`, and `i`, `j` in short loops. No `Manager`, `Helper` or `Data` where a more exact word exists. `AssetManager` is a designed name and stays. A name is read many more times than it is typed.
- **NAM-13 · SHOULD** name every variable, parameter and function for what it holds or does, in full words. A reader understands the line without searching for where the name was set.
- **NAM-16 · MUST** use one word for one thing across code and docs, and name a member after its type. A second word for the same thing reads as a second thing ([decision 120](../../../docs/coding-conventions.md#decision-one-word-for-one-thing)). *Check: review.*

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| NAM-01, NAM-02 | `main.cpp`, `CMakeLists.txt`, `CMakePresets.json`, `README.md`, `CLAUDE.md`, `AGENTS.md`, `CONTRIBUTING.md`, `SECURITY.md`, `SKILL.md`, `TODO.md`, `CODEOWNERS`, `__init__.py`, `__main__.py`, anything starting with `.`, a game's `assetsSrc/` | nothing |
| NAM-03 | a name the language or a library requires: `begin`, `end`, `operator`, GLFW names | nothing |

Python identifiers follow PEP 8.
