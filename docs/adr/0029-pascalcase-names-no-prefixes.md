---
title: "ADR 0029: PascalCase names, no prefixes"
description: "Types, concepts, enum values, template parameters, functions and all class and struct members are PascalCase; locals and parameters camelCase; constants UPPER_CASE; macros ENGINE_ upper case. No m_, s_ or k prefix and no trailing underscore. Booleans are questions. The naming rule has the forms."
updatedAt: 2026-12-28
---

# ADR 0029: PascalCase names, no prefixes

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [rules/cpp-rules.md](../design/rules/cpp-rules.md#decision-pascalcase-names-no-prefixes)

- **What:** types, concepts, enum values, template parameters, functions and all class and struct members are `PascalCase`; locals and parameters `camelCase`; constants `UPPER_CASE`; macros `ENGINE_` upper case. No `m_`, `s_` or `k` prefix and no trailing underscore. Booleans are questions. The [naming rule](../../.claude/rules/engine/files-and-naming.md) has the forms.
- **Why:** you chose it on 2026-12-27, for readable code. Rejected: `camelCase` functions with `m_`, `s_` and `k` prefixes.
- **How:** `readability-identifier-naming` in `.clang-tidy`, once the build runs it; until then, review.
- **Impact:** a member cannot share its name with a type or method it sits beside, so some take a longer name: `ViewCamera`, `DenseValues`.
