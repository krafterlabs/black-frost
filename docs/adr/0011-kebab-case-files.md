---
title: "ADR 0011: kebab-case files"
description: "C++, shader and folder names use kebab-case."
updatedAt: 2026-12-28
---

# ADR 0011: kebab-case files

- **Status:** Superseded by 30
- **Date:** 2026-12-27
- **Full record:** [rules/cpp-rules.md](../design/rules/cpp-rules.md#decision-kebab-case-files)

- **What:** C++, shader and folder names use `kebab-case`.
- **Why:** it is your rule for new files, and C++ does not require another form. Rejected: `snake_case` from the earlier design.
- **How:** `tools/checks` rejects other names; CMake's own file names stay.
- **Impact:** the trial's files are renamed when they move.
- **Since:** superseded by [PascalCase C++ files](../design/rules/cpp-rules.md#decision-pascalcase-c-files-and-module-folders) and [camelCase folders](../design/rules/cpp-rules.md#decision-camelcase-folders). Do not follow it.
