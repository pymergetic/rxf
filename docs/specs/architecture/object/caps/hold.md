# Hold

Bits 4–5 of caps byte 4 — the holder's side of the {doc}`ring`:

```
bit 4   head    word: the id of the first child; 0 when there is none
bit 5   count   word: how many children the ring holds
```

Bit 3 is free between {doc}`ring` and this pair; bits 6–7 are free (must be 0).

`head` is where a walk starts. A new child hangs last, or in front of a
named child; hanging it in front of the first one makes it the first. The
head also changes when the first child leaves.

`count` is a cache: the ring is the truth. Whoever hangs or removes a child
keeps it current, and a reader that doubts it walks the ring. The root holds
like any other object; id 0 is a valid parent.
