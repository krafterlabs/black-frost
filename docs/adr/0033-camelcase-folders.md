---
title: "ADR 0033: camelCase folders"
description: "Every folder in the engine and game repositories starts lower case, with camelCase for more than one word, and so do .cmake file names. Include paths follow. Python stays snake_case; tool-required names stay."
updatedAt: 2026-12-28
---

# ADR 0033: camelCase folders

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [rules/cpp-rules.md](../design/rules/cpp-rules.md#decision-camelcase-folders)

Supersedes: the folder part of [PascalCase C++ files and module folders](../design/rules/cpp-rules.md#decision-pascalcase-c-files-and-module-folders).

- **What:** every folder in the engine and game repositories starts lower case, with `camelCase` for more than one word, and so do `.cmake` file names. Include paths follow. Python stays `snake_case`; tool-required names stay.
- **Why:** you chose it on 2026-12-27. Rejected: `PascalCase` module folders, and `kebab-case` for folders.
- **How:** the `names` [check rule](../design/build/safety-and-testing.md#rules-from-step-1).
- **Impact:** a folder and the type named after it differ in case: `renderer/` holds `Renderer.h`.
