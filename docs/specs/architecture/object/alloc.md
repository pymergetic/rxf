# The alloc relation — the band, drawn

```{admonition} Status: v1, history
The word grid of v1. The built format is the byte band, see {doc}`../arena-bytes`:
positions are bytes from arena byte 0, and the borders and the reserve live there.

The spatial linkage: how objects lie in the band, how gaps open and close,
how ids and places resolve into each other — and the index weave that keeps
the resolution fast without a global table. Files: `words/alloc/`.
```

## Problem

Where does each object BEGIN and where does it END — how do gaps open, how
does compaction close them, how does an id become a place and back — and
how does that stay fast when the band holds a million objects?

## Decision

### The band with three objects (the live scene)

Every box is an object at its byte address; the numbers under the boxes
are the REAL places from the scene. One step = the object's span
(`alloc.span`); ABSENT span means the caps' own words say it.

```
byte:      0x000            0x0A0              0x0F8
           ┌────────────────┬──────────────────┬──────────────────┬───────────┐
           │ ROOT           │ pymergetic       │ rxf              │ free      │
           │ id 0          │ id 1             │ id 2             │ band      │
           │ span = 20w    │ span = 11w       │ span = 11w       │           │
           └────────────────┴──────────────────┴──────────────────┴───────────┘
           ◄── 160 B ────►  ◄── 88 B ────►     ◄── 88 B ────►     frontier
           root.alloc.prev = 0  (nothing before the beginning)      = 336 (0x150)
           root.alloc.next = 0  (nothing behind it YET)
```

### The gap: how it opens, how the anchors jump over it

The packer moves `rxf` forward to make room for a growing neighbour. The
gap itself keeps NO record — it exists only as the difference between two
anchors:

```
BEFORE (packed dense — the anchors are ABSENT, the caps' own words say):
           ┌──────────────┐┌──────────────┐
           │ pymergetic   ││ rxf          │
           └──────────────┘└──────────────┘
           0x0A0           0x0F8
           pymergetic has NO alloc.next: packed dense, rxf begins
           exactly where pymergetic ends — no word needed

AFTER the packer moved rxf (a gap opens — the anchors WAKE UP):
           ┌──────────────┐···················┌──────────────┐
           │ pymergetic   ││     GAP 80B    ││     rxf      │
           └──────────────┘└─────────────────┘└──────────────┘
           0x0A0           0x0F8              0x148
           pymergetic.alloc.next = 41w ───────┐
                                               │ the anchors jump over the gap
           rxf.alloc.prev = 20w ◄─────────────┘
           NO word anywhere says "gap 0x0F8..0x148" —
           the gap IS next - (place + span) = 41w - 31w = 10w = 80 B
```

### The compaction: how the gap closes

Compaction is the packer walking the anchors and closing every gap — the
objects move, the anchors FALL AWAY (packed dense again needs no word),
the ids stay:

```
THE PACKER CLOSES THE GAP (rxf slides back home):

           ┌──────────────┐┌──────────────┐
           │ pymergetic   ││ rxf          │
           └──────────────┘└──────────────┘
           0x0A0           0x0F8          ← rxf moved: byte 0x148 → 0x0F8

   what changed:
     - rxf's WORDS moved (memcpy: 88 bytes from 0x148 to 0x0F8)
     - rxf.alloc.prev FALLS AWAY (packed dense: no word needed)
     - pymergetic.alloc.next FALLS AWAY (same)
     - the frontier stays at the tail's end; the freed bytes
       return to the free band
     - rxf.identity.me STAYS 2, pymergetic's STAYS 1:
       NOT ONE IDENTITY WORD MOVED
```

### The resolution: id → place, and place → id

The alloc relation and the identity relation resolve into each other
through THE SCAN — the identity walks the alloc's footprints:

```
   ID → PLACE (the scan, identity's ..._place):

        id 1:  0x000 ──read me: 0, step 20w──►
               0x0A0 ──read me: 1 ──► FOUND: pymergetic lives at byte 160

   PLACE → ID (the existence check, the same word read backwards):

        byte 0x0A0: read the object's identity.me ──► 1
        the me word IS the answer: whoever lives here says so

   WHAT NEVER CROSSES:
        the alloc words hold OFFSETS (41w, 20w) — never ids
        the identity words hold IDS (1, 2) — never offsets
        the scan is the ONLY bridge: id → walk the footprints → me
```

The gap case is the reason the two languages stay apart: when rxf moves,
its PLACE changes and its ANCHORS change, but its NAME (me = 2) does not —
a reader holding id 2 finds it again after the compaction by the same
scan.

### The index weave: the scan that stays fast

The honest scan is O(n) — a million objects, a million me-reads per
place. The fix is not a global table (the root's context is bounded): the
index becomes OBJECTS IN THE CHAIN, one every 4096 ids — the weave grows
with the world, at the world's own pace:

```
   THE PAGES (the thumb tabs of a book):
   64 ids per page; a page's entry says WHERE its first object lies.

   THE ROOT'S CONTEXT holds the FIRST table — bounded, 64 entries:
   it covers ids 0..4095.

        root.context:  [ page 0 ][ page 1 ][ page 2 ]...[ page 63 ]
                         id 1     id 65    id 129       id 4033
                       (each entry: the byte place of the page's first object)

   THE WEAVE — every 4096 ids, an INDEX OBJECT is minted into the chain
   (a node like any other: identity, ring, chain — its payload is the NEXT
   table of 64 page entries, plus one word: the next index object's id):

        the chain, in mint-order, with the weave at work:

        root ──► pymergetic ──► rxf ──► ... 4093 more nodes ...
              ──► INDEX-1 (id 4096: table[64] covers ids 4096..8191,
                            its last word names INDEX-2's id)
              ──► ... 4095 more nodes ...
              ──► INDEX-2 (id 8192: table[64] covers ids 8192..12287, ...)
              ──► ...

        the index object is a BLOB NODE: 6 caps words + 65 payload words
        = 568 bytes per 4096 objects ≈ 0.14 bytes per object of overhead
```

**The resolution through the weave:**

```
   place(id) with the weave:
     page = id / 64
     page < 64?      → root's table[page]        (ONE word read)
     page < 128?     → INDEX-1's table[page % 64] (one hop: root → INDEX-1)
     ...each index object covers the NEXT 64 pages = 4096 ids...
     then: from the page's entry, ≤ 63 band steps to the wanted me

   the cost: O(hops) + O(63) — and the hops are ONE WORD per 4096 ids;
   a million objects: at most 244 hops, always ≤ 63 steps inside the page.
   The young arena (the scene) never mints an index object at all:
   the root's table covers everything, the weave is dormant.
```

**Who maintains the weave:**
- THE MINT — every 4096th mint spawns the next index object (minted into
  the chain like every node, its table filled from the places it saw).
- THE PACKER — it performs the moves, so it corrects the touched page
  entries as it packs: no search, its own movement log says which.
- THE FREED — cost nothing: a freed id stays a gap; the page entry still
  names the block, the walker steps over the wreck (its smashed me never
  matches), the dead stay dead.

## Reason

Word offsets are the memory layer's ONLY language, and ids never appear
in an alloc word — the weave keeps that law: its tables speak PLACES
(payload bytes, alloc's language), its identity speaks names, and the
index objects are ordinary nodes (minted, ringed, packed like any other).
The root's context stays bounded (64 entries); the growth lives in the
chain, where everything that grows lives. A global table in the root
would be a second arena inside the arena — the weave IS the arena,
indexed by itself.

## Proof

The scene: the scan places id 1 at byte 160 and id 2 at byte 248 by spans
alone (no index needed — the root's table would cover it in one word);
the drawings carry the live addresses. The packer and the weave are the
next build: the anchors, the scan and the mint already speak their
language, and this document is their contract.
