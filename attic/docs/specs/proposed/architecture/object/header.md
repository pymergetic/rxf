# The header words

```{admonition} Status: v1, history
The word grid of v1. The built format is the byte band, see {doc}`../arena-bytes`:
byte 0 is the gate, and the lengths, the type and the magic have their own laws there.
There is no lock word in the built format: the lock is bit 6 of the gate (see "The lock" there), and the doors of
the arena take the lock of the root (see "The structure under many hands"). The word `header.lock` below is what v1
planned and is not built.

Octet 0: the object's own five words. Files: `words/header/` (one per word).
```

## Problem

What does an object say about itself — before any reader knows its kind,
its parent, its content?

## Decision

**The header** — octet 0, the object's own words, one group, without a gap: the
map, the question, the write set, and the two lengths. The length words
close the group — the length word is the last word, its place is its
content's place: the context words and payload bytes ride behind the model's
words, and their two counters say them.

| Bit | Name | The word it names |
|---|---|---|
| 0 | `object.words.header.caps` | the header itself — always set |
| 1 | `object.words.header.magic` | the magic word |
| 2 | `object.words.header.lock` | the lock word — the write set's word |
| 3 | `object.words.header.context` | the context's word count (0: empty) |
| 4 | `object.words.header.payload` | the payload's byte count (0: empty) |
| 5–7 | *(the header's reserve)* | — |

### `header.caps` (bit 0)

The header ITSELF - always set, the first word of every object. An object's
size is the set bits times 8, this bit included: the header describes
itself, no +1. A WORD WHOSE BIT 0 IS NOT SET IS NOT AN OBJECT — the one
invariant every reader may assume before anything else. The caps are the
object's whole shape: what an object holds is exactly what its header says,
word for word, and where a word sits is counting the set bits before its
own. (`words/header/caps/__init__.h` is the one source of every bit's number.)

### `header.magic` (bit 1)

The question: **"is this one of ours?"** A capability like any other — an
object carries the word only where the bit is set. The magics live in
`words/header/magic.h` as readable constants ("rxf0bj!" is the object's
own). A form that must be recognisable ANYWHERE — an object at the edge of a
region, before any chain can be walked and before any type is known — takes
the bit: the ROOT carries it (the superblock of the scheme, the first thing
a bootloader or host sees at the band's base), and a firmware block will
take it for the same reason: the edge of a region must speak first.

### `header.lock` (bit 2)

*Superseded: the byte band has no lock word. The lock is bit 6 of the gate, taken by one atomic step on byte 0
(`try_lock`), and it costs no bytes. See {doc}`../arena-bytes`, "The lock". What follows is the v1 plan.*

The write set's word — coordination between carriers. Taken as the action
reaches the objects it writes; one who would break the order is only TRIED,
and on failure the action releases what it holds and starts again — nothing
waits in a cycle, so there is no deadlock. A HEADER word, beside the caps
and the magic: it is the object's own, not the band's and not the tree's.

### `header.context` (bit 3)

THE OBJECT'S CONTEXT. The word this bit names IS THE LENGTH, in words: how
many words of the object's OWN header follow the model's words, before the
payload. The caps name the words EVERY object may carry; what only ONE kind
of object carries — the root's world (where the band begins, how big it is,
the frontier, the mint), a firmware's boot words, a platform's registers —
rides as the object's own context, and this length word says it. 0 is
allowed: the bit set, the header present and empty. The context words ride
BEHIND the model's words; the payload bytes behind them — the context first,
the data behind it.

### `header.payload` (bit 4)

The object's own bytes. The word this bit names IS THE LENGTH: how many
payload bytes follow the words — and 0 is allowed (a payload that is present
and empty; the bit not set means no payload word at all). The payload begins
where the last word ends. THE LENGTH WORD IS THE LAST WORD: its place is its
content's place. THE BAND IS WORDS: the length word counts WORD-ROUNDED —
the walk steps whole words, and the TRUE length is the type's business (a
string's reader knows where the text ends); the band only needs the
footprint.

## Reason

The self-description brackets the object: the map, the question and the
write set lead (what every reader needs first), the two lengths close (what
follows). The cheap reads stay cheap — a reader that wants the shape, the
recognition or the size reads the header's own five words and nothing else.

## Proof

- The word maps held (the v1 sweep, removed with the word grid): every form's struct, comment and
  caps constant agree — `sizeof == 8 * popcount`, every word at its bit's offset.
- The scene runs: the root carries the magic ("rxf0bj!" at byte 8) and the
  context length (six: base, limit, frontier, mint, wreck head, wreck count).
