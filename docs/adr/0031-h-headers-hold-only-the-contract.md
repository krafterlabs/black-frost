---
title: "ADR 0031: .h headers hold only the contract"
description: "Headers are .h. A header holds declarations, types and constants; bodies are in .cpp, except templates and functions that must be constexpr."
updatedAt: 2026-12-28
---

# ADR 0031: `.h` headers hold only the contract

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [rules/cpp-rules.md](../design/rules/cpp-rules.md#decision-h-headers-that-hold-only-the-contract)

- **What:** headers are `.h`. A header holds declarations, types and constants; bodies are in `.cpp`, except templates and functions that must be `constexpr`.
- **Why:** you chose it on 2026-12-27: you include the `.h` to read the contract, never the implementation. Rejected: `.hpp`, and one-line accessors in headers.
- **How:** [files and modules](../../.claude/rules/engine/files-and-modules.md#rules), reviewed.
- **Impact:** `math` is no longer header-only unless all of it is `constexpr` or templates; a tool that reads `.h` as C must be told it is C++. Without link-time optimisation a small accessor costs a call. The [code snapshot](../design/history/web-trial.md#code-snapshot) keeps `.hpp`.
