# The identity relation — the chain, drawn

```{admonition} Status: v1, history
The word grid of v1. The built format is the byte band, see {doc}`../arena-bytes`:
the name is part of the object there, and the type is a field with its own widths.

The logical linkage: how ids name objects, and how the chain orders them.
Files: `words/identity/`.
```

## Problem

How does the id 1 find its object — and in what order do the nodes stand,
when ids are counters and never places?

## Decision

### The chain over the band (the live scene)

The chain is a LOGICAL thread — prev/next carry IDS, and the drawing shows
both truths at once: the ids above, the places below (which only the scan
computes):

```
   THE CHAIN IS A CIRCLE (the ids' own words — live-read after two mints),
   read in mint-order, the tail closing at the root:

           next = 1             next = 2             next = 0
        ┌──────────┐  ────────►  ┌────────────┐  ────────►  ┌──────────┐
        │   ROOT   │             │ pymergetic │             │   rxf    │
        │  me = 0  │             │   me = 1   │             │  me = 2  │
        │ prev = 2 │  ◄────────  │  prev = 0  │  ◄────────  │ prev = 1 │
        └────┬─────┘  prev = 2   └────────────┘  prev = 1   └────┬─────┘
             │                                                   │
             └───────── the tail's next comes HOME (0 = the root) ──┘

        root.next = 1: the head — pymergetic, the OLDEST (first minted)
        root.prev = 2: the tail — rxf, the NEWEST (last minted)
        rxf.next  = 0: HOME — 0 is the root's own id; the circle closes

   THE PLACES (where the ids live — the scan's answers, NOT stored):

        me = 0 ─────► byte 0x000
        me = 1 ─────► byte 0x0A0   (found by walking the band: root span 20w)
        me = 2 ─────► byte 0x0F8   (root span + pymergetic span = 20w + 11w)
```

**Note the order:** the mint threads every newborn AT THE TAIL — the
circle reads in MINT-ORDER: root → pymergetic(1) → rxf(2) → HOME, oldest
first, the way they were born. The tail's next says 0 — THE ROOT'S OWN
ID: the circle closes at home, nothing ever "ends". `find` walks the
circle ONCE and comes home; a stranger is not in the circle and stays dead.

### The resolution: id → place (the scan)

A naked id is a counter. To find its object, the scan walks THE ALLOC
RELATION (the band) and asks each object's me:

```
   find(id = 1):
        at = 0x000 ── read me ──► 0   (≠ 1, step by span 20w)
        at = 0x0A0 ── read me ──► 1   (= 1: FOUND, the object lives here)
   find(id = 99):
        at = 0x000 ── me 0, step
        at = 0x0A0 ── me 1, step
        at = 0x0F8 ── me 2, step
        at = 0x150 ── free band (no bit 0): THE STRANGER IS DEAD
```

### The mint: how the chain grows

```
   before:   root ⇄ (nothing)          world.mint = 1
   mint(1):  root.next = 1, pkg.prev = 0, pkg.next = (old first = none)
             root.prev = 1  (the tail is pkg now)
             world.mint = 2
   mint(2):  root.next = 2, rxf.prev = 0, rxf.next = 1  (the old first)
             pkg.prev = 2  (the old first hangs at the newborn)
             world.mint = 3
```

## Reason

Ids as counters keep the logical layer clean of the spatial one: the chain
answers "which node comes next" (order), the scan answers "where does this
id live" (place). When the packer moves objects, the chain's ids stand
still — only the scan's arithmetic changes. Freed unlinks AND smashes: a
stale id's me reads wrong, the scan passes it by, the name stays dead.

## Proof

The scene: `place(1)` answers byte 160, `place(2)` answers 248 — both found
by spans alone. The circle is live-read: root.next=1 (the head is
pymergetic, the oldest), root.prev=2 (the tail is rxf, the newest),
rxf.next=0 — HOME, and `find(99)` walks the circle once, comes home, and
answers none: the stranger is not in the circle.
