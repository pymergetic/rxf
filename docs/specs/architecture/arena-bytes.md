# The arena, byte by byte

```{admonition} Status: draft, written together
A design page for the band's second format. It is built section by
section, from byte 0 on, and only what has been confirmed is written
down. The built truth today is {doc}`arena-words`.
```

The band's first format is a grid of 8-byte words. This page describes a
format without that grid: an object describes itself starting at its
first byte, and only the bytes that exist are stored.

## Terms

### Image

The whole thing. It has two parts: the header part (UEFI, BIOS, WASM)
and the arena.

### Arena

The second part of the image. It can be extended beyond the original
image (after memory detection or similar). It contains the band. Its
positions are absolute: a position is a physical address.

The arena is plain space. It has no header, and nothing lives in it. Its
maximum capacity and its fill marker are data in the root object.

### Band

Lives in the arena and begins at arena byte 0. It begins ultra tiny, with
one root object, and then lengthens.

- The alloc words use the arena's absolute positions to say where the
  next object is.
- Beside that run the independent ids and the parent / child / name
  structure.
- The band is sorted by weight. The other structures are cyclic, the
  band is not, so it needs defined boundaries. At a boundary the band
  can be cut to build a descendant image that is complete and valid,
  with a defined equipment and build.

## Boundaries

Not decided yet. What is already clear:

- Inside a boundary every element of the tree is reachable. No orphans.
  This is the one hard rule.
- A high weight cannot be a child of a lower weight. Parents standing
  before their children in the band is not required, but it usually
  results from this.
- The weight order is strict, with borders in between. The part between
  two borders is a section. A cut separates cleanly at a border, and a
  section can later be created anew. It can only go back between the
  same two borders: the strict weight order allows nothing else.
- There are border objects, in the positioning chain and in the module
  tree. A border object needs only a weight value.

A first guess at the borders, in order (not decided):

1. the original image
2. with the changed content included (the original content is modified
   anyway)
3. with state data, for a living image
4. with all temp data: the end

## Byte 0

## The caps bytes

## The words

## Types

## Payload

## Alignment

## Open questions

- How many borders are there, and are their weight values fixed or
  chosen per image?
- Where do "equipment" and "build" of a descendant image live: in the
  boundary itself, or in the root?
