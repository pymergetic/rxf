# Opening a band

Opening a band: the reader's first door. Every RXF program starts the same way: bytes
arrive, and the first question is whether those bytes are a band. This chapter walks a
library user through the opening sequence — the doors of the band cluster in their
natural order — and names the C, C++ and python faces of each step.

**`BORDER_WEIGHT_ROOT` = 255** — The weight word of the root border (groups.md).

## The magic first

A band is self-describing: its root object stands at the very start, and the root
carries a magic stamp — the word rxf0bj! little endian — in its caps 6. The reader's
first door, pymergetic.rxf.intrinsic.band.open, checks exactly that; the answer carries
where the root stands, the world words (band.world.offset, .size, .mint, .end) and the
border weight. A byte array that fails the check is not a band; the door refuses it.
There is no partial trust.

## The python seat

The same door through the python face: the import line names
pymergetic.rxf.intrinsic.band and its leaf open — the binding keeps the band as a
bytearray (a pointer into the bytes, never a copy) and answers plain values, the
canonical types of the call border.

## Packed images

A shipped image is loader bytes in front of the band — [seat binary][band]. The
bootstrap scan finds the band inside the image:
pymergetic.rxf.intrinsic.bootstrap.unpack walks the 8-aligned candidates, validates
each root shape and checks the magic. That door is the seat's first read; the
boot_chain chapter spells the whole chain.

## Where to go next

The band cluster page carries the reader and writer doors, each with its full signature
and refusal semantics. The walk_objects chapter is the next step: object by object
through what open answered.

## The doors of this chapter

- {doc}`band` — `from pymergetic.rxf.intrinsic.band import open, walk`.

