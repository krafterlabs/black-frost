---
title: "ADR 0021: Own log and scopes"
description: "A few hundred lines in core/diagnostics."
updatedAt: 2026-12-28
---

# ADR 0021: Own log and scopes

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [lld/core.md](../design/lld/core.md#decision-our-own-log-and-scopes-no-logging-library)

- **What:** a few hundred lines in `core/diagnostics`.
- **Why:** it must run on the web without files or threads, and work before anything else starts. Rejected: spdlog, which adds size and its own threading; and Tracy alone, which does not cover the web.
- **How:** `std::format_to_n` into fixed ring buffers, so a message does not allocate. Measure its size cost on the web.
- **Impact:** you maintain it.
