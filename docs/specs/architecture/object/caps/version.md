# Version

Bits 4–7 of caps byte 3:

```
bit 4   current   word
bit 5   back      word
bit 6   prev      word
bit 7   next      word
```

`current` lets readers take no lock while a holder's ring changes. A writer
makes it odd before it changes the ring and even after, two higher than
before. A reader that finds it odd, or finds it changed when it has read,
reads again. Every object that holds children carries it; the root does not,
because its version is the epoch of the whole structure.

`back`, `prev` and `next` are the places for undo, history and redo: the
version to fall back to, the one before the change, the one to move forward
to.

Shares the byte with {doc}`identity`.
