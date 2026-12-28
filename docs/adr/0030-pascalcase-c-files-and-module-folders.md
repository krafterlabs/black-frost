---
title: "ADR 0030: PascalCase C++ files and module folders"
description: ".cpp, .h and .hlsl files are PascalCase, named after their main type. main.cpp and tool-required names stay. Python stays snake_case."
updatedAt: 2026-12-28
---

# ADR 0030: PascalCase C++ files and module folders

- **Status:** Accepted for files; folders superseded by 33
- **Date:** 2026-12-27
- **Full record:** [rules/cpp-rules.md](../design/rules/cpp-rules.md#decision-pascalcase-c-files-and-module-folders)

Supersedes: [kebab-case files](../design/rules/cpp-rules.md#decision-kebab-case-files)

- **What:** `.cpp`, `.h` and `.hlsl` files are `PascalCase`, named after their main type. `main.cpp` and tool-required names stay. Python stays `snake_case`.
- **Why:** you chose it on 2026-12-27, to avoid `kebab-case` in C++ and game engines. Shaders follow because they sit beside the C++. Rejected: `kebab-case`.
- **How:** the `names` [check rule](../design/build/safety-and-testing.md#rules-from-step-1).
- **Impact:** file names carry capitals, and a wrong case builds on macOS but fails on a case-sensitive disk.
- **Since:** the folder part is [superseded](../design/rules/cpp-rules.md#decision-camelcase-folders); the file part stands.
