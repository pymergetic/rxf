# The architecture

```{admonition} Status: draft
The layer map as it stands. The core is rebuilt small on the new format
(see {doc}`arena-bytes`).
```

## Problem

The design has layers that must not grow into each other: the memory, the
arena that opens it, the objects that live in it, the identity above them.
The map fixes what each layer may know.

## Decision

```{toctree}
:hidden:

object/index
module-layout
arena-bytes
locks
code
viewer
```

- The **arena** is plain space: no header, nothing lives in it. The root at
  its byte 0 carries what the arena knows about itself (the capacity, the fill
  marker, the mint), and positions are bytes from arena byte 0.
- The **object** is bytes that describe themselves: the gate byte masks the
  caps bytes, the caps bits switch the fields, one reader for every kind.
- The **identity** is logical: the id names an object, the resolution walks
  the band, the id is never part of the allocation.
- The **names** are the paths of the folders ({doc}`module-layout`): python, C and C++ spell the same module the same way.
- The **format** is the byte band ({doc}`arena-bytes`), a design of which the
  caps bytes are code. The word grid it grew out of is history
  (`attic/docs/specs/architecture/arena-words.md`).

## Reason

A layer that knows the layer below leaks into it: the allocator that lays an
identity block is an allocator that cannot be replaced, tested, or reasoned
about as memory. The separation is what keeps each layer small and provable.

## Proof

The tests of the rebuilt core are listed on {doc}`arena-bytes` ("Proof"):
the caps bytes, the layout law against a second reading of it, the arena and
its laws, the snippets as flat machine code, and the sanitizers. What the
first build had beyond that lies in `attic/tests/` until its code comes back.
