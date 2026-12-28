# Contributing

Private project. Open an issue first, branch from the default branch, open a pull request. See [git rules](.claude/rules/git.md).

## Set up once

```bash
git config core.hooksPath .githooks
```

The hook stops pushes to `master` and runs the checks.

## Checks

```bash
python3 .github/scripts/check.py
```

| Checked | By |
|---|---|
| doc front matter, links, anchors | script |
| rule descriptions and Cursor pointers | script |
| no Mermaid; every `.drawio` has its `.svg` | script |
| no code yet; no obvious secrets | script |
| pull request title, branch and headings | [workflow](.github/workflows/checks.yml) |

GitHub cannot block a merge on this plan: **do not merge while a check is red.**
