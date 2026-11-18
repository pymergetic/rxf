# The object

```{admonition} Status: built
The object model as it stands in the code. The full design, the laws and the
numbers are one page: {doc}`../arena-bytes`. The pages below describe the
word grid of v1 and are history; their groups are roles of the caps map now.
```

## Problem

What is an object, exactly — in memory, in bytes, so that every reader
(C, C++, Python) sees the same thing and the build catches a lie.

## Decision

An {term}`object` is a run of bytes in the {term}`arena` that describes
itself: byte 0 is the gate (its bit 0 is the anchor, the other bits name the
caps bytes that follow), the caps bits switch the fields, and the laws of
`object/head.h` say where each field stands and how big the whole object is.
There is one object and one reader. A kind (a module, a type, a border) is a
pattern of cap bits plus a type value, never a struct of its own.

- the fields are mostly words of 8 bytes, in the order of the caps bits;
  the type (1, 2, 4 or 8 bytes), the lengths and the payload and name bytes
  are the exceptions, with their own laws
- every object starts on an 8-byte boundary and is padded with zeros to a
  multiple of 8
- the arena is plain space: the root at its byte 0 carries the world (the
  capacity, the fill marker, the mint), and `make` places every other
  object and links it into the tree
- ids are counters, positions are bytes from arena byte 0, and the band is
  sorted by weight with borders in between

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

The v1 pages, one per group of the word grid: {doc}`header`, {doc}`alloc`,
{doc}`identity`, {doc}`ring`, {doc}`hold`, {doc}`version`, {doc}`acl`.

## Reason

One gate byte and one bit per field give every reader the same arithmetic:
the size of an object is read from its first bytes, and the place of a word
is the padded prefix plus 8 times the number of set word bits before it. No
table, no struct per kind that could drift from its caps.

## Proof

- `tests/test_rxf_object_model.py`: the model held to itself — what encode
  puts in decode gives back, what a setter writes a getter reads, the laws of
  the band on the fill and on random bands, the analyst against broken bands,
  the C core under the sanitizers.
- `tools/band_analyst.py` and `tools/sample_bootstrap.py`: the band read
  word by word, and the empty arena with its fill.
