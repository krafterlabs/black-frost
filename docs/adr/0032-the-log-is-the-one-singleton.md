---
title: "ADR 0032: The log is the one singleton"
description: "Log::Instance() is the only singleton and the only mutable global."
updatedAt: 2026-12-28
---

# ADR 0032: The log is the one singleton

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [rules/cpp-rules.md](../design/rules/cpp-rules.md#decision-the-log-is-the-one-singleton)

- **What:** `Log::Instance()` is the only singleton and the only mutable global.
- **Why:** you chose it on 2026-12-27; a log must work before anything is built and from any module. Rejected: passing a log to every constructor, and singletons for the renderer or assets, which tests cannot replace.
- **How:** [logging](../../.claude/rules/engine/logging.md#log-09--must-call-loginstancereset-at-the-start-of-a-test-that-reads-the-log).
- **Impact:** it is the named exception to "no mutable globals". Its state is shared by every test case in a program, so tests reset it, and two cases that check the log cannot run in parallel in one program.
