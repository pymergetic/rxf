# Header

The header is:

```
gate  +  [extension]  +  caps  +  [extension caps]
```

Gate and its optional extension say how far the form goes. Caps and their
optional extension say what is in it.

## Gate

Byte 0 of every object. Not a caps byte: it names itself, the lock, which
caps bytes exist, and whether a gate extension follows.

```
b7   b6  b5  b4  b3  b2  b1  b0
 |    |                   |    |
 |    |                   |    +-- this byte exists (always 1)
 |    |                   +-- lock
 |    +-- caps bytes 1…5 exist (each bit one caps byte)
 +-- gate extension follows
```

Bit 0 is always set. The object allows its own first byte; a cleared bit 0
is not an object.

Bit 1 is the lock — the one odd bit, dealt with next to the anchor. It costs
no extra bytes: one atomic step on byte 0 takes or drops it. Layout does not
depend on it — locked and unlocked objects have the same size and the same
places. Readers of byte 0 load it atomically (relaxed), because another
thread may flip bit 1 while they look.

Bits 2–6 each switch one caps byte. How many caps bytes follow is the number
of set bits among them. The lock and extension bits name no caps byte.

Bit 7 opens the gate extension. That chain is the next section.

```
0000 0001   gate only
0000 0011   gate, locked
0000 0101   gate and caps byte 1
0000 1101   gate and caps bytes 1–2
0000 0111   locked, caps byte 1
1000 0101   caps byte 1, with gate extension
1000 0111   locked, caps byte 1, with gate extension
```

## Extension

Present only when gate bit 7 is set. Stands right after the gate. Same layout
as the gate — five caps bits and a continue — so there is one shape, not two.
Existence comes from the previous byte's bit 7; the byte does not name itself.

```
b7   b6  b5  b4  b3  b2  b1  b0
 |    |                   |    |
 |    |                   |    +-- always 0 (not a gate)
 |    |                   +-- reserved (always 0; the gate's lock slot)
 |    +-- five more caps bytes
 +-- another extension byte follows
```

Bit 0 is always clear. That keeps an extension byte from looking like a gate.
Bit 1 is always clear: reserved, same place as the gate's lock, so every
header byte has five caps bits in bits 2–6. A set bit 0 or 1 here is refused.

Bits 2–6 each switch one more caps byte, after the five the gate itself can
name. The first extension byte takes caps bytes 6–10, the next 11–15, and so
on. How many caps bytes follow the whole gate+extension prefix is the number
of set caps bits across the gate and every extension byte.

Bit 7 continues the chain. This build reads up to seven extension bytes. A
longer chain is reserved and refused.

```
04          one byte: caps byte 6
84 08       two bytes: caps byte 6, then caps byte 12
84 80 80 40 four bytes: caps byte 6, empty links, then caps byte 25
```

## Caps

The bytes the gate (and its extension) said exist. Each bit switches a field
on in the object — most fields are one word of 8 bytes; a few are lengths or
flags in the prefix. Bits that belong together sit in one caps byte, so a
whole group can be absent at no cost.

Which bit means which field, and how the prefix is laid out from them, is
{doc}`caps/index`. Here the header only cares that the caps bytes stand after
gate+extension, in order, one byte per set caps bit.

## Extension caps

Optional. Stands after the caps bytes. Same shape as the gate extension: bits
0–1 clear, bits 2–6 switches, bit 7 continue. Where the gate extension names
more caps *bytes*, this chain extends what those bytes can *say* — more field
switches beyond the named map. The field list lives on {doc}`caps/index`.
