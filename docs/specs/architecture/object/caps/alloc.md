# Alloc

Bits 0–4 of caps byte 2 — how the object sits in the band:

```
bit 0   weight     one byte in the prefix: the weight class (0…255)
bit 1   span       word: how many bytes this object covers
bit 2   prev       word: id of the neighbour before it in the band
bit 3   next       word: id of the neighbour after it in the band
bit 4   reserve    word: wanted free room of a section (on border objects)
```

Bit 5 is free (must be 0).

The band is ordered by weight. An object with `weight` stands in the section
that ends at the first border whose weight is not above it. `span` is the
object's own length in the band. `prev` / `next` chain neighbours by id when
the band is not dense; packed neighbours need no chain.

`reserve` belongs on a border: the free room that section wants to keep, as
a percent of what it uses (and a floor in bytes). `make` and compaction read
it; overwriting the word changes the target at runtime.
