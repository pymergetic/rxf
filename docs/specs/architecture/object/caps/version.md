# Version

Bits 4–7 of caps byte 3 — the reader's foothold while something changes:

```
bit 4   current    word: the version the reader holds first
bit 5   back       word: where to fall back (undo)
bit 6   prev       word: the version before the change (history)
bit 7   next       word: where to move forward (redo)
```

A holder that has a ring carries at least `current`. Writers make it odd
while they change the ring and even when they are done. A reader that sees
odd, or sees `current` move under it, reads again. What "moved" means for
`back` / `prev` / `next` is the carrier's; the four words are the directions,
not a full history policy.
