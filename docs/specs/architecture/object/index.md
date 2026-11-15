# The object

```{admonition} Status: draft
The object model as it stands in the code. Every claim names the file that
holds it and the proof that runs it. One page per word group — the octets
in the map below.
```

## Problem

What is an object, exactly — in memory, in words, so that every reader
( C, C++, Python) sees the same thing and the build catches a lie.

## Decision

An {term}`object` is a span of {term}`word` positions in the {term}`arena`:

```
word 0     the caps (the header)
word 1..   the body words its caps name, in bit order
```

The {term}`caps` are 64 bits, one per body word, in the order the words
follow the header. THE OCTETS: the 64 bits are eight groups of eight, one
byte per group — each group fills its octet from the bottom and keeps the
rest as its own reserve, so a group grows inside its byte and never moves
another group's word. One folder per group under `words/`, one octet per
group in the map, one page per group in this folder. The bit numbers are
the truth; `object/words/header/caps.h` is their one source:

```{toctree}
:hidden:

header
alloc
identity
ring
hold
version
acl
```

| Octet | Group | The page |
|---|---|---|
| 0 | the header — the object's own words | {doc}`header` |
| 1 | the allocator — the band's words | {doc}`alloc` |
| 2 | the identity — who, what, where | {doc}`identity` |
| 3 | the child ring — the place among siblings | {doc}`ring` |
| 4 | the held children — the parent's view | {doc}`hold` |
| 5 | the versions — the reader's foothold | {doc}`version` |
| 6 | the access — who may touch | {doc}`acl` |
| 7 | the world's reserve | — |

**The three linkage laws** — space, name, tree: the alloc relation
({doc}`alloc`), the identity relation ({doc}`identity`), the ring relation
({doc}`ring`) — each drawn with the live scene's real places and ids.

**The size of an object is the set bits of its caps times 8** — the header is
one of the words, nothing else is stored about an object's shape. The whole
footprint adds the context words and the payload bytes (`object.bytes`). An
object is born WITH its words: it does not grow a role later; what never
grows stays narrow.

**ONE OBJECT, NO SECOND LAYOUT.** There is no per-kind struct that lays an
object's words out again. A {term}`kind` is its caps constant plus its
doors — and, where it owns words no other kind carries, a typed view over
its context. The words are read through the ONE doors every kind shares
(`object/__init__.h`): `identity_at`, `ring_at`, `hold_at`, `alloc_at`,
`magic_at`, `context_at` — a group's words are reached through the
object's own caps, and a group whose bit is not set is NOT in the object.

**The word map.** Every kind documents its whole object as a word list in
its header comment; the sweep-checked rule is the constant itself:
`popcount(kind_caps) == the documented words` (`tools/map_check.py`).

### The kinds

| kind | the words (in bit order) | words | context | bytes |
|---|---|---|---|---|
| root | caps, header.magic, header.context, alloc.weight/span/prev/next, identity.me/type/prev/next/name, hold.head/count | 14 | 6 (the world) | 160 |
| module | caps, identity.me/type/prev/next/name, ring.parent/prev/next, hold.head/count | 11 | — | 88 |

A ring member carries NO identity block — its existence is its place in the
parent's ring. A NODE — a value, a blob, a type, the root, a module that a
naked handle must reach — carries the block. "bytes" counts the words and
the context; the payload bytes follow when the payload bit is set, and are
NOT in these numbers.

A kind is its caps plus its doors; "module", "class", "function" are the
value of the type word — a module IS the node whose type says "module".
THE ROOT IS THE ONE EXCEPTION: no type object may claim it (the type would
have to contain itself — the first circular lie), so its type word is the
ROOT TYPE, type id 0 — not an object, a reserved word of the type space.
Everything else hangs in the tree and takes its type from it; the beginning
stands alone and says 0.

### The doors

The makers and takers live WITH THEIR KIND — every maker takes the arena
first:

- `object/root.h` — `..._open` (THE opener: the root placed at byte 0, the
  superblock, the loop-of-one, the world), `..._limit`, `..._frontier`,
  `..._grow`, `..._first_child`; `root_world_at` answers the world as the
  typed view over the root's context
- `object/module.h` — `..._spawn` (THE maker: cut, mint, push), the
  member doors (find, first, next), `..._count`, `..._peer_next`
- `object/__init__.h` — the ONE doors: the group views
  (`identity_at`, `ring_at`, `hold_at`, `alloc_at`, `magic_at`,
  `context_at`) and the size laws (`words_bytes`, `context_bytes`,
  `payload_bytes`, `whole_bytes`, `bytes`)
- `words/identity/identity.h` — `..._place` (the band scan: where the id
  lives), `..._find` (the one-pass finder), `..._mint` (a fresh id from the
  world's counter, threaded at the circle's tail), `..._unlink` (cut and
  smash)
- `words/ring/ring.h` — `..._push`, `..._unhook`, `..._find` (the ring
  operations; the ring holds ids, never data in place)

### The standard types

A type IS an object; its payload carries the words of its kind. The
instances are kinds that already exist:

| type | instance kind | the type's words |
|---|---|---|
| string, string<N> | a payload node | element, encoding, fixed |
| bytearray | a payload node | element, encoding, fixed |
| list<T> | a holder; elements are payload members | element |
| map<K,V> | a holder; entries are payload members with {key-id, value-id} | key, value |
| struct | a payload node; fields are the TYPE's named children | none |
| class | a payload node; fields and functions are the TYPE's children | none |

The rule for list and map: **a child is an object allocated through the
allocator — what the ring holds is its id.** A list never stores data in
place; it stores references, so nothing inline moves when the list grows.

The word-by-word scene — a freshly opened arena, the root, the first two
spawns — lives in {doc}`../arena-words`.

## Reason

One header word with one bit per body word gives every reader the same
arithmetic: the size is a popcount, the offset of a word is the count of set
bits before it. No table, no per-object bookkeeping beside the span. The bit
order — the header's own five words first (map, question, write set, the
two lengths), the graph's groups behind them, the cargo at the end — keeps
the cheap reads cheap: the self-description leads, the data closes.

One reader for every kind removes the second layout truth: a per-kind
struct could drift from its caps constant (the very lie the old map-check
sweep existed to catch), and a door that reads through the caps cannot.

## Proof

- The kind caps hold: every constant sits where the docs promise — the
  golden, the word count, the caps bit, the octet discipline, the footprint
  (`tools/map_check.py`).
- The scene runs: a root, two minted modules, both pushed into the ring,
  the chain finds them, the scan places them, a stranger stays dead
  (`tools/sample_modules.py`, `tools/band_analyst.py`).
