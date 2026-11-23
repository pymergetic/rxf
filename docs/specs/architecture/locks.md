# Locks: only the environment of a write

```{admonition} Status: draft
A proposal, written on 2026-11-23 after the owner called the lock of the root a bottleneck. Nothing on this page is
built, and nothing is agreed. "The structure under many hands" in {doc}`arena-bytes` stays the description of how the
band works today.
```

## Problem

Today one lock (the lock of the root) and one epoch guard the whole structure. Every door that writes takes the lock,
so the writers run one at a time, and every write moves the epoch, so every read that overlaps any write is thrown
away and read again. {doc}`arena-bytes` says so itself ("correct, not parallel"), and in the C stress test (four
writers, three readers) about one reader answer in a hundred is a real one. How many `make` a second one or four
writers do has not been measured.

Most of what a write touches is not shared. This page asks for the smaller rule: **a door locks what it writes, and
nothing else.**

## What exists

| Fact | Where it is held |
|---|---|
| Every object has a lock bit (bit 6 of its gate), taken and given back in one atomic step; the doors take only the one of the root, the law `locks` names any other that is set | `object/__init__.h`, `analyst` |
| Every holder has `version_current`: odd while one of its rings changes, two higher after; `children` reads a ring as one piece and checks it | "The structure under many hands" |
| One epoch in the root: odd while a door writes, two higher after every write; a door that reads reads it before and after | `arena/__impl__.c` |
| The ring of a holder holds ids, never positions: moving an object does not touch the ring of its parent | "The place in the ring" |
| The index of the ids is an accelerator: a table with one position per id, checked against the object that stands there; a wrong or missing entry costs time and never gives a wrong answer | "The index of the ids" |
| `reserve` and `commit` take room at the frontier and then write | `pymergetic_rxf_arena_reserve`, `commit` |
| A hole is a valid empty object with no identity, so it has no id and is not in the index of the ids. The holes are found by a walk over the band from the lowest one (`world.hole_head`), bounded by `world.hole_max` | `take_hole`, "Holes" |
| The register of the free ids, the mint and the circle of the ids (every `make` appends at its end through the root) are global | `thread_identity`, `take_id` |
| A word is written byte by byte (`pymergetic_rxf_object_store`), so a reader that is not stopped can read half of it | `object/layout.h` |
| Making the register of the free ids, or the index, can make a section grow and move objects | "Free ids", "A section grows" |

## The footprint of a `make`

Read from `make_core`. The first and the third part touch nothing that anybody else touches.

| Part | What it does | Shared? |
|---|---|---|
| 1. Check | parent, type, `before`, weights, size: reads | no |
| 2. Room | look for a hole by a walk, find the section, grow it (move objects) when it is full, move the frontier, count the holes | yes: the allocation |
| 3. Fill | words, context, payload and name written into the room that only this door knows | no |
| 4. Publish | take an id (a free one, else the mint), append to the circle, set the anchor of the root, hook into the ring of the parent, write the entry of the index | the ids and the circle: yes. The ring: the parent and its neighbours only. The index entry: one word |

## Decision

### The rule (proposal)

1. A door takes the locks of its **footprint**: the objects and the few shared things that it writes. It takes them
   one after another and gives each back as soon as its part is done, so that no door holds two at the same time,
   except `move` (rule 6). Nothing waits in a cycle, so there is no deadlock.
2. A door that reads takes no lock. It checks what it read (rule 8).

### The small shared things (proposal)

3. Each has one lock and is taken only for its own short part:

| Thing | It holds | Taken by |
|---|---|---|
| the **ring** of a holder | its children, `hold_head`, `hold_count`, `version_current` | the lock bit of the holder; `make`, `move`, `release` |
| the **allocation** | the frontier, `limit`, the holes and their counters, the borders of the sections | the room of `make`, the room of `release` |
| the **ids** | the mint, the register of the free ids, the head and the tail of the circle | the publish of `make`, `release` |
| the **index** | one word per id | no lock: an atomic store of one word. Making the index larger is exclusive (rule 7) |
| an **object** | its words and its payload, when somebody writes them | the lock bit of the object |

   Where the locks of the allocation and the ids stand (a word of the root, or the lock bit of an object that stands
   for the thing) is open.
4. **Fill outside the lock.** `make` reserves the room under the lock of the allocation, fills the object with no lock
   (part 3 is the longest part), and publishes it under the lock of the ids and the lock of the parent. An object is
   visible to a walk only when it is whole: the gate, byte 0, is written last, with release order, and the hole that
   is left behind it is written before.
5. **Release** takes the lock of the parent for the ring, then the lock of the ids for the circle and the register,
   then the lock of the allocation for the hole. The hole joins the holes that touch it, the two neighbours **in the
   band**, so that is part of its environment.
6. **`move`** takes the locks of two rings. It takes them in the order of the ids of the two holders and only *tries*
   the second: when that fails, it gives back what it holds and begins again.
7. **Exclusive.** A door that moves objects that are alive (the growth of a section, `compact`, the larger index, the
   larger register) takes the allocation and the ids, waits until no door is in the middle of a part, and treats an
   instance that is in use (see {doc}`code`, rule 18) as a wall. It is rare, and it is the only door that stops
   the others.

### What a read checks (proposal)

8. The one epoch is split, so that a write only upsets the reads that it can upset:
   - `moves` counts the doors of rule 7. A position that was found by id is good while it is the same.
   - `tree` (see {doc}`code`) counts releases and moves in the tree. A path that was resolved is good while it is the
     same.
   - `version_current` of a holder, as today, for a read of a ring.
   - A read of several words of one object that have to agree uses the version of the object when it has one.
   A `make` upsets none of these for an object that it did not touch. The epoch stays for a read of the whole band
   (`stable`, the analyst, the viewer): every writing door still moves it, with one atomic add and no lock.
9. **A word is stored whole.** A word that a reader may read while it is written is stored with one atomic 64-bit
   store, not byte by byte as `pymergetic_rxf_object_store` does today. The primitive is one of the table in {doc}`code`
   (`__atomic_store_n`).

### The holes need an index of their own (proposal)

10. The index of the ids cannot hold the holes, because a hole has no id. A **hole index** is a second accelerator of
    the same kind: an object of the section `index` with buckets by size, each bucket holding positions of holes.
    An entry is checked against the hole that stands there (is it a hole, how big is it), and an entry that is
    wrong costs time and never gives a wrong answer. It is kept under the lock of the allocation, built again by
    one walk, and may be left out of a saved image. `hole_max` stays. With it, `take_hole` no longer walks the band.

## Reason

The footprint of a write is small, and most of the time of a `make` is the part that touches nothing shared. Locks that
follow the footprint make the writers in different parents run side by side, and make a read depend on what it read, so
that a write of somebody else does not throw it away. The rule is the one the owner gave on 2026-11-23: secure the
environment, nothing more.

The price is more locks and rules for them, and a harder proof. It is paid once, in the doors.

## Proof

Nothing below exists yet.

- **The laws:** the fuzzer and the analyst hold every law of the band after many writers in many parents, with the
  thread sanitizer (`tests/test_rxf_locks.py`, `tests/rxf_c/door_race.c` extended).
- **A walk never sees half:** a walker runs while writers `make` and `release`; every object it meets is whole.
- **No deadlock:** random `move` between holders in both directions, many writers, ends.
- **The gain is measured, not believed:** the same stress test as today (four writers, three readers) reports how many
  reader answers are real and how many `make` a second there are; the numbers of today are the ones to beat.
- **A dead writer:** a writer is killed at each point where it holds a lock (fault points in the doors); the analyst
  names what it left and `recover` clears it, one lock at a time.

## Open

- Where the locks of the allocation and the ids stand.
- How a reserved room shows in the band while it is filled, so that a walk and the joining of holes leave it alone.
- The circle of the ids: every `make` writes its end, so it is the next thing that the writers meet. It could be
  appended without a lock (a compare-and-swap, a primitive that is not in the table yet), cut into pieces, or the
  law that it runs in the order of creation could go.
- The size of the hole index, and its buckets.
- Whether the epoch, kept for a read of the whole band, is also split.
- Whether the user of an intrinsic writes into objects (a run writes into its own) under the lock bit of the object, or
  has a door for it.
