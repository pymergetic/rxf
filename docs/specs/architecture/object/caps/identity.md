# Identity

Bits 0–3 of caps byte 3:

```
bit 0   me         word: this object's id
bit 1   prev       word: id of the previous object in the mint circle
bit 2   next       word: id of the next object in the mint circle
bit 3   name_len   one byte in the prefix; that many name bytes at the end
```

`me` / `prev` / `next` are a circle over ids, not places. Walk the circle to
meet every live id in mint order; the root closes it. Places in the band are
a different chain ({doc}`alloc`).

`name_len` of 0 means no name and costs nothing. A name has no dot inside —
paths join names with dots between objects.
