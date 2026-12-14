# Locks: only the environment of a write

```{admonition} Status: draft
A proposal, written on 2026-11-23 and rewritten on 2026-11-25 after the owner's three ideas: ids that are counted,
holes that are objects, and a lock for the environment of a write and for nothing else. Nothing on
this page is built, and nothing is agreed. "The structure under many hands" in {doc}`arena-bytes` stays the
description of how the band works today.
```

## Problem

Today one lock (the lock of the root) and one epoch guard the whole structure. Every door that writes takes the lock,
so the writers run one at a time, and every write moves the epoch, so every read that overlaps any write is thrown
away and read again. {doc}`arena-bytes` says so itself ("correct, not parallel"), and in the C stress test (four
writers, three readers) about one reader answer in a hundred is a real one. How many `make` a second one or four
writers do has not been measured.

Most of what a write touches is not shared. This page asks for the smaller rule: **a door locks what it writes, and
nothing else**, and it changes the two places where the doors meet the most: the giving of ids and the finding of room.

## What exists

| Fact | Where it is held |
|---|---|
| Every object has a lock bit (bit 6 of its gate), taken and given back in one atomic step; the doors take only the one of the root, the law `locks` names any other that is set | `object/__init__.h`, `analyst` |
| Every holder has `version_current`: odd while one of its rings changes, two higher after; `children` reads a ring as one piece and checks it | "The structure under many hands" |
| One epoch in the root: odd while a door writes, two higher after every write; a door that reads reads it before and after | `arena/__impl__.c` |
| The ring of a holder holds ids, never positions: moving an object does not touch the ring of its parent | "The place in the ring" |
| An id comes from the register of the free ids (the lowest first) or else from `world.mint`, which counts up. The register is an object that grows, doubles, and so can make a section grow | `take_id`, "Free ids" |
| The index of the ids is an accelerator: a flat table with one position per id, checked against the object that stands there (its `identity.me`); a wrong or missing entry costs time and never gives a wrong answer | "The index of the ids" |
| A hole is a valid empty object with no identity: the gate `23`, a length, zeros. The holes are found by a walk over the band from the lowest one (`world.hole_head`), bounded by `world.hole_max`. A hole is at least 8 bytes | `take_hole`, "Holes" |
| The room behind the frontier is no object; `reserve` and `commit` take it | `pymergetic_rxf_arena_reserve`, `commit` |
| Every object that the arena makes has an identity (3 words) and a place in a ring (3 words), so it is at least 56 bytes | `make_core` |
| The circle of the ids: every `make` appends to its end through the root | `thread_identity` |
| A word is written byte by byte (`pymergetic_rxf_object_store`), so a reader that is not stopped can read half of it | `object/layout.h` |
| Making the register of the free ids, or the index, can make a section grow and move objects | "Free ids", "A section grows" |

## The footprint of a `make`

Read from `make_core`. The first and the third part touch nothing that anybody else touches.

| Part | What it does | Shared? |
|---|---|---|
| 1. Check | parent, type, `before`, weights, size: reads | no |
| 2. Room | look for a hole by a walk, find the section, grow it (move objects) when it is full, move the frontier, count the holes | yes: the allocation |
| 3. Fill | words, context, payload and name written into the room that only this door knows | no |
| 4. Publish | take an id, append to the circle, set the anchor of the root, hook into the ring of the parent, write the entry of the index | the ids and the circle: yes. The ring: the parent and its neighbours only. The index entry: one word |

## Decision

### The rule (proposal)

1. A door takes the locks of its **footprint**: the objects and the few shared things that it writes. It takes them
   one after another and gives each back as soon as its part is done, so that no door holds two at the same time,
   except `move` (rule 15). Nothing waits in a cycle, so there is no deadlock.
2. A door that reads takes no lock. It checks what it read (rule 17).

### Ids are counted (proposal)

3. The root has one word, `next`, the id that comes next. **Giving an id is one atomic add on `next`**, with no lock,
   no register and no look at the index. The id 0 is the root and is never given.
4. **The rule is only to count forward.** There is no register of free ids and no intent to hand an old id out again:
   `next` only goes up. A released object's id therefore stays unused for a long time — with a thousand million ids a
   second, more than five hundred years before a 64-bit `next` turns round. That quiet stretch is a **consequence** of
   counting, not a guarantee anybody may lean on. After the turn (rule 5) an old id can name a new object; that is
   inevitable, not a design goal.
5. When `next` does turn round (it is a 64-bit word, and it goes on at 1), every id it gives is first looked up, and a
   used one is skipped. This is the only time an id is asked about before it is given; it is slow and it does not
   matter.
6. So the **register of the free ids goes**: the object, its border `registers` (weight 96), the python module `gaps`,
   the law `free ids` and the check of the ids. `world.mint` becomes `next`.

### The index of the ids is a hash table (proposal)

7. The ids are no longer dense, so the index cannot be a table with one place per id. It is a **hash table** of
   `(id, position)` for the objects that are alive, about twice as big as their number. It stays an accelerator, as
   today: nobody needs it to give an id, an entry is checked against the object that stands there, and a band
   without it is slower and not wrong.
8. An entry is written with atomic stores and no lock; making the table larger is exclusive (rule 14). How an entry
   is taken away (a mark where it stood) is open.

### Holes are objects (proposal)

9. **A hole is an object with an identity.** It has a type `hole`, the word `identity.me`, and a payload of zeros whose
   length fills the room. It has no place in the circle and none in a ring: it is the only kind of object that has
   an id and is in neither (the corpse of a released object, a piece of free room, or the last hole). The smallest hole is the smallest form that can say that (16 bytes). The law "an object
   without an identity is a hole" becomes "an object of the type `hole`".
10. **The whole band is covered.** The room behind the frontier is a hole too, the last one, up to `limit`. There is no
    frontier as a word of its own: it is where the last hole begins. The band grows by making the last hole longer.
11. **Making room is cutting a hole.** A new object is cut from the **back** of a hole that is big enough. The hole
    stays where it is and keeps its id; only its length becomes shorter, with one compare-and-swap on the length. The
    one who wins the swap owns the piece it cut, fills it with no lock, and writes its gate last, with release order.
    The length of a hole is kept at the width it has, so that the swap changes a value and nothing else.
12. **A hole is taken whole or left with at least the smallest hole.** No gap is left that is too small to be a hole,
    so there is no dust and no migration. A hole that does not fit this is passed over.
13. **A release makes a hole of the object where it stands.** It leaves the ring and the circle, its type becomes
    `hole`, the words it no longer needs and the rest of its payload become zeros, and it keeps its `identity.me`.
    Draft reading: that is the **corpse** of the object and the hole in one — same id, same place — not a second
    object invented for the free room. For every door but the allocation, an id that names a hole is `missing`. When a
    hole is taken whole, the object that stands there is a **new** object with a **new** id, and the id of the corpse
    ends at that moment; a hole that is cut keeps its id. So a release gives no id and takes none, and an id is not
    handed from the corpse to a new object. The other reading (release mints a fresh hole id) is open below; both fit
    the picture in a way.
    - **Joining holes goes to the right only.** A hole takes the hole that stands directly behind it (that one's id
      dies). A release does it for its own right neighbour; the left neighbour takes the new hole later, when it is
      next looked at, or in a sweep. The law "two holes never touch" becomes "two holes may touch for a while".
    - **The hole index.** To find a hole by size, buckets by size hold the **ids** of holes, an accelerator of the same
      kind as the index of the ids. An id stays good when objects move, so nothing has to be written again when a
      section grows or the band is compacted. An entry is checked against the hole it names. It may be left out of a
      saved image.

### The few locks that remain (proposal)

14. **Exclusive** is a door that moves objects that are alive (the growth of a section, `compact`, a larger hash table).
    It waits until no door is in the middle of a part, and it treats an instance that is in use (see {doc}`code`, rule
    18) as a wall. It is rare, and it is the only door that stops the others.
15. The locks, and what each one is for:

| Thing | Taken by | Notes |
|---|---|---|
| the **ring** of a holder | `make`, `move`, `release` | the lock bit of the holder; `move` takes two, in the order of the ids, and only tries the second |
| a **hole** that is cut | `make` | no lock: one compare-and-swap on its length |
| the **ids** | everybody | no lock: one atomic add (rule 3) |
| the **index** entry | `make`, `release` | no lock: an atomic store |
| the **circle** | `make`, `release` | the end of the circle and the root: open (see below) |
| an **object** | whoever writes its words or payload | the lock bit of the object |

### What a read checks (proposal)

16. A walker meets a piece that was cut and is not yet written (its gate is not set): it answers `busy` and walks again,
    as every read does that did not hold still.
17. The one epoch is split, so that a write only upsets the reads that it can upset:
    - `moves` counts the doors of rule 14. A position that was found by id is good while it is the same.
    - `tree` (see {doc}`code`) counts the moves in the tree. A path that was resolved is good while it is the same.
      An id needs nothing within the life of a band (rule 4): the worst that can happen is `missing`.
    - `version_current` of a holder, as today, for a read of a ring.
    - A read of several words of one object that have to agree uses the version of the object when it has one.

    A `make` upsets none of these for an object that it did not touch. The epoch stays for a read of the whole band
    (`stable`, the analyst, the viewer): every writing door still moves it, with one atomic add and no lock.
18. **A word is stored whole.** A word that a reader may read while it is written is stored with one atomic 64-bit
    store, not byte by byte as `pymergetic_rxf_object_store` does today. The primitive is one of the table in {doc}`code`
    (`__atomic_store_n`); the compare-and-swap of rule 11 is new in it.

## Reason

The footprint of a write is small, and most of the time of a `make` is the part that touches nothing shared. What the
writers met most were the id (a register that grows) and the room (a walk over the band under a lock). Counting the id
takes the first away without a lock. Counting forward is the whole rule; that an old id stays quiet for ages, and that
it can name a new object after the turn, both follow from that and are not sold as a promise. Holes that are objects
make every byte of the band an object, so that making room is the same act as making anything else: one swap on a
length. What is left is a ring of a holder, the end of the circle, and the rare exclusive door.

The price is more rules for the doors, a hash table instead of a table, one more kind of object that the viewer, the
analyst and the tests have to know, and a harder proof. It is paid once, in the doors.

## Proof

Nothing below exists yet.

- **The laws:** the fuzzer and the analyst hold every law of the band after many writers in many parents, with the
  thread sanitizer (`tests/test_rxf_locks.py`, `tests/rxf_c/door_race.c` extended). The laws `holes`, `free ids` and
  `index` change as the rules above say.
- **Ids:** many threads give ids and every one is different; a band made to turn `next` round skips the used ones.
- **A walk never sees half:** a walker runs while writers `make` and `release`; every object it meets is whole, and a
  piece that is being cut makes it answer `busy`.
- **No dust, no deadlock:** random makes and releases leave no gap smaller than the smallest hole; random `move` between
  holders in both directions ends.
- **The gain is measured, not believed:** the same stress test as today (four writers, three readers) reports how many
  reader answers are real and how many `make` a second there are; the numbers of today are the ones to beat.
- **A dead writer:** a writer is killed at each point where it holds a lock or has cut a piece (fault points in the
  doors); the analyst names what it left and `recover` clears it.

## Open

- **The circle of the ids.** Every `make` writes its end, so it is the next thing that the writers meet. It could be
  appended without a lock (a compare-and-swap), cut into pieces, or the law that it runs in the order of creation
  could go.
- **How an entry of the hash table is taken away,** how it grows, and how it is checked in a band that was written
  by hand.
- **The sections.** A hole stands in a section by its position. A bucket of the hole index holds holes of many
  sections, so a weighted object looks only at the holes between its two borders.
- **The rooms before the borders** (`gap`) are holes now, with ids. The borders' reserve is counted the same way.
- **The smallest hole,** and whether a hole that is only `identity.me` is allowed to be that small in every place the
  walk and the analyst read.
- **Whether a sweep** that joins the holes to the left runs by itself, at a release, or only when asked.
- **The id that turns round:** skip the used ones (rule 5) or refuse (`no_space`).
- **The corpse and the hole.** Rule 13's draft reading: the hole is the corpse of the released object (same id, same
  place), and a new object cut from it is another object with a new id — a cadaver that still occupies the room, not
  yet "another object". The other view, that a release already makes a new thing with a new id, costs one more id for
  each release and gives a clean `missing` at once instead of an id that names a hole. Both are right in a way; which
  one the format says is open.
- **A status for a dead id:** `missing` for an id that names a hole (proposed), or a status of its own (`dead`) that
  says that the object did live.
- **Whether the epoch** that stays for the whole band is also split.
- **Whether the user of an intrinsic** writes into objects (a run writes into its own) under the lock bit of the object,
  or has a door for it.
