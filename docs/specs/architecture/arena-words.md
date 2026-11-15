# The arena, word by word

```{admonition} Status: v1 — the built truth
This is the band's FIRST format: the word grid. The code in
`src/pymergetic/rxf/object/` speaks this page, and the proofs
(sample, analyst, sweep) run against it. The SECOND format — the
byte band, where the gate byte masks its own description and roles
have width laws — is proposed in {doc}`arena-bytes`.
```

A freshly opened arena, read the way the machine reads it: from memory
address 0, word 0, one word per line. ONE object is in it — the root. This is
the boot state, the whole world before anything is spawned; the rest of the
band is free.

The scene's numbers: band limit 4096 bytes; the frontier stands at 160,
right behind the root. The root's caps, checked against the popcount law
(`words/header/caps.h` is the one source): bits 0, 1, 3, 8, 9, 10, 11, 16, 17, 18, 19, 20, 32, 33 set → `0x3001F0F0B` — 14 caps words (112 bytes), then
the world's six words as the context: 160 bytes in all, span 20 words.

The root is the superblock of the scheme: the first thing a bootloader or a
host sees at the band's base. That is why it carries the MAGIC — the one
object that must be recognisable before any chain can be walked and before
any type is known. The magic word is the first of its body's words and
answers "rxf0bj!". The world knows its place on bare metal: `base` says
where the band begins — the address behind the bootloader (on the host the
arena pointer itself, on metal the linker's gift); `limit` says how big the
band is; and `mint` is the world's COUNTER: the root is id 0, and the mint
hands out 1, 2, 3 — plain counting, never a place.

```
address   word  caps bit      the word           value             what it says
────────  ────  ───────────  ─────────────────  ────────────────  ──────────────────────────────────────
0x0000    w0    0             header.caps        caps          0x3001F0F0B  the header: 14 words, the context behind the magic
0x0008    w1    1             header.magic       magic         "rxf0bj!"   the superblock's question: one of ours?
0x0010    w2    3             header.context     words         6           six context words ride at the object's end
0x0018    w3    8             alloc.weight       weight        max         PINNED: the beginning never moves
0x0020    w4    9             alloc.span         span          20          the whole footprint, words 0..19
0x0028    w5    10            alloc.prev         prev          0           nothing before the beginning
0x0030    w6    11            alloc.next         next          0           nothing behind it yet: the free band
0x0038    w7    16            identity.me        me            0           who lives here: the root, id 0
0x0040    w8    17            identity.type      type          0           the ROOT TYPE: type 0 - the world, not a module
0x0048    w9    18            identity.prev     prev          0           the loop of one: the tail is the root
0x0050    w10   19            identity.next     next          0           the loop of one: the chain opens here
0x0058    w11   20            identity.name      name          0           no name: the beginning answers to none
0x0060    w12   32            hold.head          head          0           no children: the ring is empty
0x0068    w13   33            hold.count         count         0           empty
0x0070    w14   (header.context)     world.base          base          ⟨the base⟩   where the band begins - behind the bootloader
0x0078    w15   (header.context)     world.limit         limit         4096        the band's bytes
0x0080    w16   (header.context)     world.frontier      frontier      160         the next newborn is carved
0x0088    w17   (header.context)     world.mint          mint          1           the next id to hand out: plain counting
0x0090    w18   (header.context)     world.wreck_head    wreck_head    0           no wrecks
0x0098    w19   (header.context)     world.wreck_count   wreck_count   0           none
────────
0x00A0    ..    the frontier: 160 bytes carved, the band behind the root is free to the limit
```

## Reading it

- **The root is the band's first object** — no superblock before it, no
  padding. Its 14 caps words take w0..w13, its context (the world, six
  words) takes w14..w19.
- **The root is not a module - it is the world**: it holds children like one
  and answers a name word like one, but nothing contains the beginning, and
  no type object may claim it — its type word is the ROOT TYPE, type id 0, a
  reserved word of the type space, not an object.
- **The root is the superblock**: the magic word rides first in its body and
  answers "rxf0bj!" — the edge of a region must speak first.
- **The beginning carries the full alloc set** — weight at max (PINNED: the
  packer's fixed point), the span (the whole footprint — where the free
  band begins), and the two anchors.
- **The chain is the loop of one** — me = prev = next = 0: the root is head
  and tail at once, and 0 doubles as none. The first spawn threads a newborn
  in behind the root.
- **Everything behind the root is free band** — from byte 160 to the limit:
  3936 bytes, and the frontier names where the next newborn is cut.

## The first two spawns: pymergetic, then pymergetic.rxf

The scene is the language's own first line: `import pymergetic` then
`import pymergetic.rxf` — and the second is THE FIRST ONE'S CHILD: rxf
hangs at pymergetic, not at the root. The tree is a TREE, not a flat list:
each import is one parent's child, the dotted name is the path down the
tree. Each node is a named holder (identity block, no context, no
payload): 11 caps words, 88 bytes, cut at the frontier, minted into the
circle, pushed into ITS PARENT's ring.

An id is a COUNTER, never a place: pymergetic is minted id 1, rxf id 2. The
resolution walks the band — each object's me is the existence check, each
step is the object's whole footprint.

```
address   word  caps bit      the word           value             what it says
────────  ────  ───────────  ─────────────────  ────────────────  ──────────────────────────────────────
0x00A0    w20   0             header.caps        caps          0x3071F0001 the header: 11 words - a node with its block
0x00A8    w21   16            identity.me        me            1           who lives here: id 1, the MINT's first
0x00B0    w22   17            identity.type       type          ⟨module type⟩ what this is: a module - a real one
0x00B8    w23   18            identity.prev       prev          0           the circle: behind the root
0x00C0    w24   19            identity.next       next          2           the circle: rxf follows, mint-order
0x00C8    w25   20            identity.name      name          ⟨"pymergetic"⟩ the name object (interned, shared)
0x00D0    w26   24            ring.parent        parent        0           the containing module: the root
0x00D8    w27   25            ring.prev          prev          2           the previous sibling: rxf - the ring of two
0x00E0    w28   26            ring.next          next          2           the next sibling: rxf - the ring closes
0x00E8    w29   32            hold.head          head          2           its first child: rxf, the package's package
0x00F0    w30   33            hold.count         count         1           one child in its ring
────────
0x00F8    w31   0             header.caps        caps          0x3071F0001 the second module: the same shape
0x0100    w32   16            identity.me        me            2           who lives here: id 2, the mint's second
0x0108    w33   17            identity.type       type          ⟨module type⟩ a module - the same kind
0x0110    w34   18            identity.prev       prev          1           the circle: pymergetic hangs before it
0x0118    w35   19            identity.next       next          0           HOME: the tail closes at the root
0x0120    w36   24            ring.parent         parent        1           the containing module: PYMERGETIC (import pymergetic.rxf!)
0x0128    w37   25            ring.prev           prev          1           the previous sibling: pymergetic
0x0130    w38   26            ring.next           next          1           the next sibling: pymergetic - the ring of two
0x0138    w39   32            hold.head           head          0           no children yet
0x0140    w40   33            hold.count          count         0           empty
0x0148    w41   34            hold.name           name          ⟨"rxf"⟩     the name object (interned, shared)
────────
0x0150    ..    the frontier: 336 bytes carved, the band is free to the limit
```

## What the two spawns change at the root

Four words at the root move; everything else stands (live-read):

```
0x0050    w10   19            identity.next     next          1           the circle's head: pymergetic
0x0048    w9    18            identity.prev     prev          2           the circle's tail: rxf, the newest
0x0060    w12   32            hold.head          head          1           ONE child: the ring starts at pymergetic
0x0068    w13   33            hold.count         count         1           one child (rxf hangs at pymergetic!)
0x0088    w17   (header.context)     world.mint          mint          3           the next id to hand out
0x0080    w16   (header.context)     world.frontier      frontier      336         where the next newborn is cut
```

## Reading the two

- **A real module's type word names the module type** — an object, spawned
  into the tree like any other; the root's type word says 0, the reserved
  ROOT TYPE.
- **The ring and the chain are two different truths**: the ring says who
  hangs under whom (pymergetic at the root; rxf at PYMERGETIC — the
  dotted name is the path down the tree); the chain says who is reachable
  by a naked handle (root → pymergetic → rxf → home, in mint-order — the
  mint appends at the tail, so the chain reads the way they were born,
  whatever the tree's shape). The tree is the ring's shape; the chain is
  the mint's order; neither is the other.
- **The ids are counters** (pymergetic 1, rxf 2, the mint now says 3): a
  node's me says its NAME, and the scan finds its place by walking the band.
  The day the packer moves objects, the names stay and the alloc anchors
  carry the places.
- **The world moved twice** (mint 1 → 3, frontier 160 → 336): the root's
  own words did not grow — the band grew. The root's span still says 20: it
  describes itself, not the band.
