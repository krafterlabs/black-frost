---
title: "audio: sound and music"
description: "Low-level design of audio: sound and music."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# audio: sound and music

> **Context**: Low-level design of audio. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

A `Mixer` with four buses, short sounds decoded at load and music streamed. The behaviour is designed; the interface is not.

## Module contract

| Item | Design |
|---|---|
| Responsibility | play sound effects and music |
| May use | `jobs`, `math`, `assets`, `platform`, `core`; miniaudio, stb_vorbis (private) |
| Main types and ownership | `Engine` owns the `Mixer`; callers hold voice ids |
| Lifecycle | `Update` once a frame; silent until the first tap or key; stops when hidden |
| Errors | past `MAX_VOICES` the oldest quietest effect drops; music never |
| Threading | not designed: how the audio callback thread shares data with the main thread |
| Tests | the sample sprite makes a sound; nothing else is specified |
| Built at | [step 8](../plan/build-plan.md#steps-2-to-11) |

## Public headers

Declared so far: `Mixer`, `Update()` once a frame, and `play` returning a voice id with stop and volume by id. No signatures.

## Audio

Code: `engine/systems/audio/`, miniaudio private. Step 8.

- Buses: master, music, effects, interface; each with volume and mute, saved in settings.
- Short sounds are decoded at load (WAV); music streams (Ogg). At most `MAX_VOICES`; the oldest quietest effect is dropped.
- `play` returns a voice id; stop and volume by id.
- Sound starts after the first tap or key, and stops when the page is hidden.
- Deferred: positional sound and effects (first game that needs distance), adaptive music.

## Not designed

- All signatures and the voice id type.
- The audio thread model.
- Unit tests, and behaviour when no audio device exists.

## Key takeaways

- Music is never dropped.
