# The hold words

```{admonition} Status: v1, history
The word grid of v1. The built format is the byte band, see {doc}`../arena-bytes`:
the hold words are the roles `hold_head` and `hold_count` of its caps map.

Octet 4: the parent's view of its ring. Files: `words/hold/`.
```

## Problem

How does a parent answer "what do I hold" without walking its whole ring?

## Decision

**The held children** — octet 4. The PARENT'S view of its ring: where it
starts and how long it is:

| Bit | Name | The word it names |
|---|---|---|
| 32 | `object.words.hold.head` | this object's first child (0: empty) |
| 33 | `object.words.hold.count` | how many children the ring holds |
| 34–39 | *(the hold's reserve)* | — |

### `hold.head` (bit 32)

This object's first child — the ring's start point, the one word a walker
needs to begin. 0: the ring is empty, the object holds nothing. THE HEAD IS
THE FIRST CHILD, AND IT STAYS: pushes join at the tail, the head's own
`next` never moves. The head changes in exactly ONE case — the head child
itself leaves, and the head hands its place to its next (live: unhooking
pymergetic moved the root's head from 1 to 2, the only two moments the word
moved in the whole scene).

### `hold.count` (bit 33)

How many children the ring holds — A CACHE, NOT THE TRUTH. The ring is the
truth; the count is what the parent answers without walking, and whoever
pushes or unhooks keeps it current (live: 0 → 1 → 2 → 1 → 0 — the count
followed every push and unhook of the scene exactly). A reader that doubts
the count walks the ring — one round, and the ring cannot lie.

The NAME does not live here: it answers "who am I in the tree", not "what
do I hold" — the name lives with the identity (octet 2, bit 20). THE HOLD
SAYS CHILDREN, NEVER NAMES.

## Reason

Head and count are the parent's two questions ("where do I start, how many
are mine") answered in two words, while the ring (octet 3) carries the
structure. Two views of one truth, no duplicated data: remove the count and
the ring answers everything, slowly; keep it and the everyday ask stays
O(1). THE PARENT IS THE PARENT, 0 INCLUDED: the root's id is 0 and its
hold moves like any other's — a door that skipped the root's head and count
would leave the tree's own bookkeeping stale (the live unhook caught
exactly that ghost).

## Proof

Live-read from the running scene: in the ring-of-two case the root's head
and count moved at every push and unhook — head 0→1→2→0, count
0→1→2→1→0 — and the empty ring came home (0/0), as it began. In the TREE
case (import pymergetic.rxf): the root's count says ONE (rxf hangs at
pymergetic, whose own count says one) — every parent's hold tells only its
own ring, and the dotted name is the path of hold.heads down the tree. The word maps held (the v1 sweep, removed with the word grid): every
holding form's head and count sit at bits 32/33's offsets.
