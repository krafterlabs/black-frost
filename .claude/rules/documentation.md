---
description: Docs, decision records and diagrams.
---

# Documentation

## Docs

- Docs live in `docs/`. Each page has frontmatter with `title`, `description` and `updatedAt` (`YYYY-MM-DD`).
- Every doc set (the root docs, and the docs of each app or package that has its own) shows its folder tree layout. Update the tree when folders change.
- `docs/architecture.md` holds the domain model, high-level, low-level and sequence diagrams.
- A decision that is costly to reverse gets an ADR in `docs/adr/`, copied from `0000-template.md`. Accepted ADRs are superseded, not rewritten.
- Open work goes in `docs/TODO.md`.
- Update the docs in the same pull request as the behaviour they describe.
- Say "designed" or "not built" for what does not exist yet.
- Mark a choice made for the owner as not confirmed.

## Diagrams

- Architecture diagrams are draw.io files in `docs/diagrams/`: `name.drawio` (source) and `name.svg` (export). Pages show the SVG and link the source.
- Never Mermaid, ASCII art or a screenshot. A folder tree is a `text` block, not a diagram.
- To draw or change one, follow the `architecture-docs` skill in `.claude/skills/architecture-docs/`.
- CI fails on a Mermaid block in `docs/` and on a `.drawio` file without its `.svg`.
