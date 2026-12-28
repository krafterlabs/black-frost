---
title: "control: commands, queries and undo"
description: "Low-level design of control: commands, queries and undo."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# control: commands, queries and undo

> **Context**: Low-level design of control. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

Every outside edit is a command on one queue, drained between frames. The editor, overlay and agents use the same queue.

## Module contract

| Item | Design |
|---|---|
| Responsibility | one queue through which outside edits reach the scene; later queries, schema and undo |
| May use | `reflect`, `scene`, `assets`, `core` |
| Main types and ownership | `CommandQueue` owns queued commands and later the undo history |
| Lifecycle | `Commands.Drain` is the first edit point of each frame |
| Errors | `CommandResult` with `Done`, `Pending` or `Failed`; past `MAX_QUEUED_COMMANDS` the request is refused |
| Threading | applied on the main thread; posting from another thread is not designed |
| Tests | not listed beyond the step 7 queue |
| Built at | queue at [step 7](../plan/build-plan.md#steps-2-to-11); undo and schema later |

## Public headers

`engine/framework/control/`: `commands/`, `queries/`, `schema/`, `undo/`. `Command` and `CommandResult` are below. The undo rules are in [the editor design](../subsystems/editor-design.md#undo-and-redo).

## Commands

A command may finish now or later, so it returns a ticket.

```cpp
struct CommandResult {
    enum class Status : u8 { Done, Pending, Failed };
    Status State = Status::Done;
    Value ResultValue;    // when done
    Error Failure;        // when failed
    Ticket PendingTicket; // when pending
};

class Command {
public:
    virtual ~Command() = default;
    [[nodiscard]] virtual CommandResult Apply(CommandContext&) = 0;
    virtual void Undo(CommandContext&) {}
};
```

Moving an entity is `Done`. A screenshot is `Pending` until the GPU readback completes. Callers poll the ticket between frames.

## Not designed

- `CommandContext`, `CommandRegistry`, `Value`, `CommandQueue` and query signatures.
- Thread safety of posting, needed by `remote`.
- The access levels (read, mutate) as types.

## Key takeaways

- Read directly, write by command.
