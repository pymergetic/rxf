# Ring

Bits 0–2 of caps byte 4 — the child's side of the tree:

```
bit 0   parent    word: the id of the holder
bit 1   prev      word: the id of the previous sibling
bit 2   next      word: the id of the next sibling
```

Bit 3 is free (must be 0). {doc}`hold` sits on bits 4–5.

The children of a holder form a circle: the last child's `next` is the first,
the first child's `prev` is the last, and a single child points at itself.
Hanging a child in or taking it out changes the ring words of the child and
its two neighbours, and the holder's {doc}`hold` words. Walking the ring is
one round; it needs no array and no end marker.

The ring holds ids, never positions, so objects can move in the band without
touching it.
