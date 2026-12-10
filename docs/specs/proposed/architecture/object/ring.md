# The ring relation — the tree, drawn

```{admonition} Status: v1, history
The word grid of v1. The built format is the byte band, see {doc}`../arena-bytes`:
the ring words are the roles `ring_parent`, `ring_prev` and `ring_next` of its caps map.

The structural linkage: how children hang under a parent, seen from both
sides. Files: `words/ring/`, `words/hold/`.
```

## Problem

How does a parent hold its children, and how does a child know its siblings
— without an array, without an index, without storing data in place?

## Decision

One ring, TWO views — and both are drawn live, every value read from the
running scene:

### The ring of one (the first child)

```
   push(root, pymergetic) — the parent's first child:

   BEFORE: root.hold.head = 0, root.hold.count = 0

   THE WRITES (live-read after the push):
        pymergetic.ring.prev  = 1   (ITSELF: the ring of one closes on its own)
        pymergetic.ring.next  = 1   (ITSELF)
        pymergetic.ring.parent = 0   (the root)
        root.hold.head  = 1
        root.hold.count = 1

   ┌────────────────────────────────────┐
   │   ROOT (id 0)                      │
   │   hold.head = 1, hold.count = 1    │
   └───────────────┬────────────────────┘
                   │ parent = 0
          ┌────────┴─────────┐
          │ pymergetic (id 1)│
          │ prev ──┐  next ──┼──┐
          └────────┼─────────┼──┘
                   └── ITSELF ┘ (the ring of one:
                    prev = next = 1, round and round alone)
```

### The ring of two (the second child — A SECOND SIBLING)

The same parent gains a second child: `push(root, rxf)` — the ring was
pymergetic alone. (THE TREE'S OWN SHAPE IS THE NEXT DRAWING: the scene's
`import pymergetic.rxf` makes rxf PYMERGETIC's child, not the root's —
the push is the same door, the parent is just pymergetic there.)

```
   push(root, rxf) — the ring was pymergetic alone:

   THE WRITES (live-read after the push):
        rxf.ring.prev = 1          (the old last — pymergetic)
        rxf.ring.next = 1           (closes at the head — pymergetic)
        pymergetic.ring.next = 2    (the old last points at the newborn)
        pymergetic.ring.prev = 2    (the head's prev is the new last: rxf)
        root.hold.count = 2         (the head STAYS: pymergetic is still first)

                    ┌──────────────────────────────────────┐
                    │              ROOT (id 0)             │
                    │  hold.head = 1, hold.count = 2       │
                    └──────────────┬───────────────────────┘
                                   │ parent = 0
                 ┌─────────────────┴─────────────────┐
        ┌────────┴────────┐                ┌──────────┴─────┐
        │ pymergetic (id 1)│ ── next = 2 ──► rxf     (id 2) │
        │ prev = 2         │ ◄── prev = 1 ── │ prev = 1       │
        └────────┬─────────┘   └── next = 1 ──►└───────┬────────┘
                 └────────────── the ring closes ─────┘
        live: pymergetic.prev = 2, pymergetic.next = 2
              rxf.prev = 1, rxf.next = 1
              (each points at the OTHER, round and round)
```

**THE PUSH ORDER, in one sentence:** the newborn takes the old last's
place at the tail — the old last's `next` closes at the newborn, the head's
`prev` moves to the newborn (the head's `next` NEVER changes), the parent's
`count` follows. The head is the FIRST child; new children join at the END.

### The tree, the language's own shape (the live scene)

`import pymergetic` then `import pymergetic.rxf` — the second import is
THE FIRST ONE'S CHILD: the push is the same door, the parent is
pymergetic. THE TREE IS A TREE, not a flat list; the dotted name is the
path down it. Live-read, every value:

```
                    ┌──────────────────────────────────────┐
                    │              ROOT (id 0)             │
                    │  hold.head = 1, hold.count = 1       │
                    └──────────────┬───────────────────────┘
                                   │ pymergetic.ring.parent = 0
                          ┌────────┴─────────┐
                          │ pymergetic (id 1)│ ◄── ring of one: prev = next = 1
                          │ hold.head = 2,   │     (the root's ONLY child)
                          │ hold.count = 1    │
                          └────────┬─────────┘
                                   │ rxf.ring.parent = 1  (import pymergetic.rxf!)
                          ┌────────┴─────────┐
                          │ rxf      (id 2)   │ ◄── ring of one: prev = next = 2
                          │ hold.head = 0,   │     (pymergetic's only child)
                          │ hold.count = 0    │
                          └──────────────────┘

   live: root.hold = (1, 1)         pymergetic.ring = (parent 0, prev 1, next 1)
         pymergetic.hold = (2, 1)   rxf.ring = (parent 1, prev 2, next 2)
         rxf.hold = (0, 0)
```

### The unhook: how a child leaves (live-read)

```
   unhook(pymergetic) — the HEAD leaves the ring of two:

        rxf.ring.prev = 1, rxf.ring.next = 1   (the ring of one closes on rxf)
        root.hold.head = 2                       (the head hands its place to its next)
        root.hold.count = 1
        pymergetic's ring words all go 0          (the child stands alone)

   AFTER (live): root.head = 2, root.count = 1 | rxf: prev = 2, next = 2

   unhook(rxf) — the last leaves:

        root.hold.head = 0                       (the ring empties: home)
        root.hold.count = 0
        rxf's ring words all go 0

   AFTER (live): root.head = 0, root.count = 0 — the empty ring, as it began.
```

### What the ring holds: ids, never data

```
   a list of three numbers:
        holder ──ring──► blob_item("a") ──ring──► blob_item("b") ──ring──► ...
   the numbers live in the ITEMS' payload bytes; the ring carries only ids.
   The list grows: a new item is minted anywhere in the band and hooked in —
   NOTHING INLINE MOVES, because nothing inline is stored.
```

## Reason

A ring needs no array and no end marker: insertion is four pointer writes,
removal is four, walking is one round (the head's prev is the last — one
round is all). The two views (hold at the parent, ring at the children) are
ONE structure: remove the parent's head and the walker cannot start; remove
the children's ring and the parent holds a dangling id. THE PARENT IS THE
PARENT, 0 INCLUDED: the root's id is 0 and 0 is a valid parent — the unhook
moves the root's head and count like any other's. The name lives neither
here nor in hold — it answers "who am I" (identity, bit 20).

## Proof

Live-read from the running scene: the ring of one closes on itself
(prev = next = 1), the ring of two closes through both (each points at the
other), the tree scene hangs rxf AT PYMERGETIC (rxf.ring.parent = 1,
pymergetic.hold = (2, 1), root.hold = (1, 1) — ONE child at the root), the
unhook of the head moves head AND count, the unhook of the last empties the
ring (0/0) — and the values above are the values the doors answered, not
the prose's guess.
