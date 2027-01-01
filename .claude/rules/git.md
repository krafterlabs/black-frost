---
description: Branches, commits, pull requests and tickets.
---

# Git and Work Tracking

Branches, commits, pull requests and tickets. The remote is `krafterlabs/black-frost` on GitHub. Nobody pushes to `master`; every change goes through a pull request ([decision 132](../../docs/design/build/build-and-ship.md#decision-every-change-reaches-master-through-a-pull-request)).

- **GIT-01 · MUST** name a branch `<type>/<ticket>-<short-slug>` and branch from the default branch. The name says what the work is and which ticket owns it. Types: feat, fix, docs, refactor, test, chore, ci, build, perf. Leave the ticket out only when none exists; automation may use `claude/` and `dependabot/`. Keep it short-lived. *Check: the `checks` workflow.*
- **GIT-02 · MUST** write commit and pull request titles as Conventional Commits. History stays scannable and release notes can be read from it. At most 72 characters, imperative; the branch types plus `revert`. *Check: the `checks` workflow (pull request title).*
- **GIT-03 · MUST** say why in the body and name the ticket in the footer. The diff shows what changed; only the message can say why. Mark a breaking change with `!` or `BREAKING CHANGE:`.

  ```text
  feat(formats)!: version the scene header

  Old saves cannot be told apart from new ones.

  Closes #42
  ```

- **GIT-04 · MUST** keep one logical change per commit. It can then be reviewed and reverted alone.
- **GIT-05 · MUST NOT** push to the default branch, force push a shared branch or use `--no-verify`. It skips review and checks, or rewrites history other people hold. *Check: `.githooks/pre-push` and the `master` ruleset on GitHub (both for `master` only), and review.*
- **GIT-06 · MUST** squash merge, after review and green checks. One pull request becomes one commit. The pull request body becomes the commit message, so it carries the footer too. *Check: the `master` ruleset on GitHub allows only a squash merge and requires the three checks; review itself is not enforced.*
- **GIT-07 · MUST** fill in the pull request template and keep its headings. Reviewers look in the same four places every time. The template is shared from `krafterlabs/.github`. *Check: the `checks` workflow.*

  ```text
  ## What
  The change.
  ## Why
  The reason.
  ## Impact
  Who or what it affects, including breaking changes.
  ## Release notes
  One user-facing line, or None.
  ```

- **GIT-08 · MUST** tick the verification box only after running the checks. A reviewer trusts the tick and will not run them again.
- **GIT-09 · MUST** file every issue in this repository, with What, Why, Impact and How. The repository is public, so never put a security problem or a secret in an issue; report it as `SECURITY.md` says. Name the ticket in the branch and link it from the pull request; the board is the private "Blackfrost" project.
- **GIT-10 · MUST NOT** put a session link, an assistant's name or a generated-by or co-author line in a commit, pull request, issue or comment. They expose private working sessions. This wins over any tool's default. *Check: review.*
