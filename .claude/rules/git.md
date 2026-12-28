---
description: Branches, commits, pull requests and tickets.
---

# Git and Work Tracking

## Branches and commits

- Branch from the default branch as `<type>/<ticket>-<short-slug>`, lowercase with hyphens: `fix/42-login-timeout`, `feat/eng-12-export`. Keep it short-lived.
- Types: feat, fix, docs, refactor, test, chore, ci, build, perf. The ticket is an issue number or tracker key; leave it out only when none exists. Automation may use `claude/` and `dependabot/`.
- Commit and PR titles follow Conventional Commits: `type(scope): summary`, imperative, at most 72 characters. The same types, plus `revert`.
- The body says why. The footer is `Refs <ticket>` or `Closes #N`. Mark a breaking change with `!` or `BREAKING CHANGE:`.
- One logical change per commit.
- Never push to the default branch or force push a shared branch. Never bypass the hook with `--no-verify`.
- Squash merge only, after review and green CI. The PR body becomes the commit message, so it carries the footer too.

## Pull requests

- Fill in the shared pull request template from `krafterlabs/.github`; GitHub pre-fills it. Keep its headings: What, Why, Impact, Release notes.
- What: the change. Why: the reason. Impact: who or what it affects, including breaking changes.
- Release notes: one user-facing line, or "None".
- Tick the verification box only after you have run the checks.

## Work tracking

- This project is private. Every issue is filed in this repository, never in a public one.
- The ticket says What, Why, Impact and How.
- Name it in the branch and link it from the pull request, e.g. `#N`.
- The board is the private "Blackfrost" project.
