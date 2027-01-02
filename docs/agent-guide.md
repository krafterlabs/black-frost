---
title: "Agent guide: working with AI agents"
description: "How an AI agent makes, builds, tests and checks a Blackfrost game or works on the engine, and what it cannot do."
updatedAt: 2027-01-02
---

# Agent guide

An agent works through text files and commands. It does not drive the editor: remote control of the running game is designed and [not built](design/modules/editor.md#agents-and-mcp).

## Work on a game

1. Make the project: `bfrostTool new <folder>` (`build/sdk/bin/` in a clone, after [installing](manual/install.md)).
2. Start the agent in that folder. It reads `AGENTS.md` (`CLAUDE.md` imports it): commands, layout, engine API and rules.
3. Ask for one change at a time, with its test: "Write the test first, then the code."
4. Have it run `bfrostTool test .` before it says a change is done.
5. Look at the result yourself: `bfrostTool package .`, then run the app, or open it in the [editor](editor-guide.md).

The engine's headers, in `build/sdk/debug/include/` or the installed `debug/include/`, are the reference. Tell the agent to read a header before it uses a name from it.

A working example to copy from: [write gameplay](manual/gameplay.md). Errors: [troubleshooting](manual/troubleshooting.md).

## Work on the engine

The repository's [AGENTS.md](../AGENTS.md) is the guide: branches, commands, where files go, code and test rules. In short:

| Step | Command |
|---|---|
| set up | `make setup FOR="build web check"` (Mac) |
| test | `make test` |
| everything | `make check` |

Work reaches `master` only through a pull request. The rules are in [`.claude/rules/`](../.claude/rules/bfrost/bfrost.md).

## What an agent cannot check today

| Check | Why |
|---|---|
| the picture and the sound | no screenshot or capture command; a person looks and listens, or runs it under a virtual display |
| clicks in the editor | no commands or scripted input |
| a web build in a browser | nothing opens it |
| Mac behaviour from Linux | only a Mac run shows it |

Ask the agent to say what it did not run.
