# Ring

Bits 0–2 of caps byte 4 — the child's view of the tree:

```
bit 0   parent    word: id of the holder
bit 1   prev      word: id of the previous sibling
bit 2   next      word: id of the next sibling
```

Bit 3 is free (must be 0).

An object in a parent's ring carries all three. The ring is a circle of ids:
one child, `prev` and `next` point at itself; more children link as siblings.
The ring never stores positions in the band — only ids. The parent's view of
the same ring is {doc}`hold`.
