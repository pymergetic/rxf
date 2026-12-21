# Header

```
gate  +  [extension]  +  caps  +  [extension caps]
```

The gate and its extension say which caps bytes exist. The caps bytes — 1 to
5, then the extension caps 6 and up — say which fields the object has.

## Gate

Byte 0 of every object. It is not a caps byte: it says that an object starts
here, whether it is locked, which of caps bytes 1–5 exist, and whether an
extension follows.

```
b7   b6  b5  b4  b3  b2  b1  b0
 |    |                   |    |
 |    |                   |    +-- this byte exists (always 1)
 |    |                   +-- lock
 |    +-- caps bytes 1…5 exist (each bit one caps byte)
 +-- gate extension follows
```

Bit 0 is always 1. A byte with bit 0 clear is not the start of an object.

Bit 1 is the lock. It costs no extra byte: one atomic step on byte 0 takes or
drops it. A locked and an unlocked object have the same size and the same
places. A reader of byte 0 loads it atomically (relaxed), because another
thread may flip bit 1 while it looks.

## The lock protocol

One lock per object is not enough when a change spans several objects:
a ring rebuild writes the two neighbours and the holder, a move
rewrites the pairs of an index. The protocol is the **id order**:

- **Take in ascending id order, drop in reverse.** Whoever changes
  several objects takes their gate locks in ascending id order. Two
  writers that touch the same objects then queue in the same order
  and never deadlock.
- **A move writes the new bytes first, then rebinds.** The new place
  is written while the old object still stands; the index pair is
  flipped last. Old bytes are reusable only when no index and no lock
  points at them.
- **A reader sees each object whole.** A reader that holds no lock
  reads the gate, the caps and the words of one object under that one
  gate load; a concurrent change shows it the old or the new state,
  never a torn one. A walk that spans several objects reads each
  object on its own and does not promise a consistent snapshot across
  them without taking the locks.
- **The run count beats the lock.** `code.use.count` (and every later
  hold count) is not taken under the gate lock: a running core pins
  its object without locking it, and a writer must leave a pinned
  object where it is (see {doc}`caps/use`).

Bits 2–6 each switch one caps byte, caps 1 to 5. The number of caps bytes is
the number of set bits among them. Bit 7 says that an extension follows.

```
0000 0001   gate only
0000 0011   gate, locked
0000 0101   gate and caps byte 1
0000 1101   gate and caps bytes 1–2
0000 0111   locked, caps byte 1
1000 0101   caps byte 1, with extension
1000 0111   locked, caps byte 1, with extension
```

## Extension

Present only when gate bit 7 is set. It stands right after the gate and
continues the map: five more caps bits per byte, for caps bytes 6 and up.

```
b7   b6  b5  b4  b3  b2  b1  b0
 |    |                   |    |
 |    |                   |    +-- always 0 (not a gate)
 |    |                   +-- reserved (always 0; the gate's lock slot)
 |    +-- five more caps bytes
 +-- another extension byte follows
```

Bits 0 and 1 are always 0. Bit 0 keeps an extension byte from looking like a
gate. Bit 1 is the gate's lock slot, reserved, so every header byte has its
five caps bits in bits 2–6. A set bit 0 or 1 is refused.

Bits 2–6 of the k-th extension byte switch caps bytes 5k+1 … 5k+5: the first
takes caps bytes 6–10, the next 11–15, and so on. Bit 7 says that another
extension byte follows.

```
04          one byte: caps byte 6
84 08       two bytes: caps byte 6, then caps byte 12
84 80 80 40 four bytes: caps byte 6, then caps byte 25 (the two middle bytes
            only continue the chain)
```

## Caps

The caps bytes stand after the gate and its extension, one for every set caps
bit, in number order. What a bit inside them switches is on
{doc}`caps/index`.

## Extension caps

Caps bytes 6 and up stand after caps byte 5, in number order, and work like
any caps byte: a set bit switches a field on.
