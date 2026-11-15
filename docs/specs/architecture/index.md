# The architecture

```{admonition} Status: draft
The layer map as it stands. Each document names its proof.
```

## Problem

The design has layers that must not grow into each other: the memory, the
arena that opens it, the objects that live in it, the identity above them.
The map fixes what each layer may know.

## Decision

```{toctree}
:hidden:

object/index
arena-words
arena-bytes
```

- The **allocator** owns the memory: word offsets in, word offsets out. It
  knows nothing of ids.
- The **arena** opens the region: it places the ready-made root object and
  answers where the free memory starts.
- The **object** is the span: header word, body words, bit order — the form
  is the template, the ready thing is the thing.
- The **identity** is logical: the id names an object, the resolution goes
  through the allocator, the id is never part of the allocation.
- The **format** has two ages: v1, the word grid (built, proven —
  {doc}`arena-words`), and v2, the byte band (proposed — {doc}`arena-bytes`):
  the gate byte masks its own description, roles have width laws instead of
  word slots, and absence is free down to the byte.

## Reason

A layer that knows the layer below leaks into it: the allocator that lays an
identity block is an allocator that cannot be replaced, tested, or reasoned
about as memory. The separation is what keeps each layer small and provable.

## Proof

The running proofs: the arena test (open, spawn, find, free) and the
allocator test (bump, release, fit reuses, split, refuse) hold their layers
separately — the allocator test mentions no id, and the arena test builds
the identity on top.
