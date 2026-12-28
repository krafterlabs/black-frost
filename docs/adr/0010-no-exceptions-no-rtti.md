---
title: "ADR 0010: No exceptions, no RTTI"
description: "Compile with -fno-exceptions -fno-rtti."
updatedAt: 2026-12-28
---

# ADR 0010: No exceptions, no RTTI

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [rules/cpp-rules.md](../design/rules/cpp-rules.md#decision-no-exceptions-and-no-rtti)

- **What:** compile with `-fno-exceptions -fno-rtti`.
- **Why:** smaller web builds and visible failure paths. Rejected: exceptions, which cost size on the web and must match in every library.
- **How:** `Result` everywhere; a library that throws is built apart and caught at its wrapper. Jolt's RTTI option must match.
- **Impact:** a library that reports errors only by throwing is a poor choice.
