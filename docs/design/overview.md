---
title: "Blackfrost"
description: "Start here: what Blackfrost is, where it stands and which note holds what."
updatedAt: 2026-12-27
tags: [type/implementation, topic/game-engine, topic/architecture]
status: active
---

# Blackfrost

> **Context**: Start here: what Blackfrost is, where it stands and which note holds what. Up: [review order](index.md).

![Blackfrost logo](assets/blackfrost-logo.svg)

## Goal

Blackfrost is your own engine for games: web and macOS first, Windows and Linux early, Android and iOS later. 2D, 2.5D and 3D, high visual quality at 60 FPS (frames per second) or better, open-source parts, readable class-based C++, easy for AI agents to drive, able to package games that earn money.

## Where it stands, 2026-12-27

| Item | State |
|---|---|
| A [web trial](history/web-trial.md) | built and measured on an iPhone and an M1 Pro |
| Web trial code (the new engine is not started) | engine modules, a demo game and a runtime; C++20; local Git repository, no remote |
| Release web build | no tracing or remote control; not yet tested on a phone |
| Rendering, ray modes, sphere physics | working |
| Entities, scripts, audio, asset loading, streaming | not built |
| Where games live | separate projects; the demo has not moved out yet |
| [The design](architecture/hld.md) | written 2026-12-27, mostly not built; each choice's state is in [decision records](decisions.md) |
| Which game is made first | a small 2.5D one, not yet described |

## What has been done

| Date | Done | Record |
|---|---|---|
| 2026-12-26 | web trial built, benchmarked natively and on the web, and traced on an iPhone and a Mac | [web trial](history/web-trial.md) |
| 2026-12-26 | first independent review of the code and notes | [principal review](history/reviews.md) |
| 2026-12-27 | trial code moved into layered engine modules, before you asked for design only | [today's layout](architecture/01-today-the-trial-is-not-this.md#today-the-trial-is-not-this-yet) |
| 2026-12-27 | local Git repository, first commit `0144a79`; old build output moved to the Trash | [decision](research/stack.md#decision-the-code-is-a-local-git-repository) |
| 2026-12-27 | reference engines analysed, and a second review of the proposed layout | [comparisons](research/stack.md#how-the-sampled-engines-compare), [findings](history/reviews.md#design-review-of-the-layout) |
| 2026-12-27 | these notes rewritten around the design | this folder |
| 2026-12-27 | two more reviewers agreed changes to the design | [design](architecture/hld.md) |
| 2026-12-27 | unproven design points checked against official sources; six corrected | [verification](research/research.md#how-it-was-checked) |

The pre-move code backup went to the Trash on 2026-12-27; the [code snapshot](history/web-trial.md#code-snapshot) keeps the trial source.

**Designed only:** the three layers, `gpu` and render frame, render paths, `engine.py`, commands and type descriptions, scenes, editor, agent server, game packaging, Windows and Linux. No code has changed since the first commit.

## Where to read

Build from [start here](start-here.md); the [review order](index.md) maps every folder and note.

## Do and do not

| Do | Do not |
|---|---|
| Grow the engine from one small game | Build a general engine and look for a game later |
| Measure before and after each change | Trust an estimate over a measurement |
| Test on a real phone early | Judge performance from the Mac alone |
| Keep the simulation free of window, graphics and audio code | Let library types spread through gameplay code |
| Add a library when a game needs it | Add libraries because they are popular |

If shipping matters more than owning an engine, use [Godot](https://godotengine.org/).

## Decision: the engine is named Blackfrost

**What:** the engine is Blackfrost. Its emblem is three faceted ice spikes inside a bevelled black-ice hexagon, with `BLACKFROST` over a spaced `ENGINE` in Archivo, wide and extra bold.

**Why:** you chose the name for its cold, strong sound, and the emblem to carry it.

**How:** use the name in documents and on anything a person sees. Code keeps `engine::`, `ENGINE_` and `engine.py`. Logo files are in `assets/`:

| File | Use |
|---|---|
| [logo](assets/blackfrost-logo.svg) | emblem and name side by side: documents, sites, the editor |
| [emblem](assets/blackfrost-mark.svg) | the emblem alone |
| [mono mark](assets/blackfrost-mark-mono.svg) | one colour, taken from the text around it |
| [icon](assets/blackfrost-icon.svg) | app icon, 64 pixels and up |
| [small icon](assets/blackfrost-icon-small.svg) | favicon and 16 to 32 pixels |
| [splash](assets/blackfrost-splash.svg) | the reference animation for the [splash screen](lld/app.md#splash-screen-and-version-stamp) |
| [animated splash page](assets/splash-animated.html) | the same animation with the right lettering, in a browser while online |
| [splash image](assets/png/splash-1920x1080.png), [logo on dark](assets/png/logo-on-dark.png), [on light](assets/png/logo-on-light.png), [transparent](assets/png/logo-transparent-for-dark.png) | finished images with the right lettering |
| [emblem](assets/png/emblem-1024.png) and [icons](assets/png/icon-1024.png) in `assets/png/` | 16 to 1024 pixels |
| `assets/splash/` | the separate pieces the engine draws the splash from |
| `assets/appIcons/`: [macOS](assets/appIcons/macos/blackfrost.icns), [Windows](assets/appIcons/windows/blackfrost.ico), `linux/`, `web/`, `ios/`, `android/` | the engine's desktop, phone and web app icons |
| [identity board](assets/identity-board.html) | the whole design on one page |
| [everything in one zip](blackfrost-brand.zip) | a copy of `assets/` as first exported; `assets/` is newer |

Colours: black ice `#03060b`, frost white `#f4fbff`, ice blue `#8fd0f2`, deep ice `#1d6597`. Typeface: Archivo, width 125, weights 800 and 500 (Open Font License).

In the SVG files the lettering is live text: without Archivo installed it falls back to Helvetica or Arial until converted to shapes.

**Impact:** trademarks, domains and repository names are not checked; check them before anything is public.

## Decision: a small 2.5D game first

- **What:** game one is a small 2.5D game. It was first chosen for you; you confirmed it on 2026-12-27.
- **Why:** it needs less art and a smaller renderer. Rejected: a 3D game first.
- **How:** build sprites, cameras and layers before 3D model work.
- **Impact:** tracing and glTF work wait. You can still change this before step 3 of the [build plan](plan/build-plan.md).

## Decision: keep the code snapshot

- **What:** keep [the snapshot](history/web-trial.md#code-snapshot). This was chosen for you too.
- **Why:** its source is not in the Git history, and review line numbers point at it. Rejected: deleting it.
- **How:** leave `history/code/` as it is, and change code only in the working copy.
- **Impact:** the folder holds out-of-date source.

## Links

- [The design](architecture/hld.md) and the [code snapshot](history/web-trial.md#code-snapshot).
- The code is in `~/Desktop/products/web-3d-engine`; it has no remote.

## Open questions

- Should game one defer the on-screen overlay, Basis texture compression and meshoptimizer until a measurement asks? A review advised it; scope is unchanged until you decide.
Full list with defaults: [coverage](plan/coverage.md#choices-you-still-have-to-make).

- Which shader compiler replaces glslang? **Default, not yet confirmed by the owner.** Keep glslang pinned and trial Slang ([defaults](plan/coverage.md#defaults-for-open-technical-choices)).
- Is a WebGPU renderer for RmlUi worth writing for game UI (user interface)? **Default, not yet confirmed by the owner.** No ([defaults](plan/coverage.md#defaults-for-open-technical-choices)).
- Does Dawn draw on an Android phone?
