# Meta

Bits 6–7 of caps byte 1:

```
bit 6   magic     one word
bit 7   context   one byte in the prefix (the count), then that many words
```

`magic` is a stamp. The root carries it, and opening a band checks it: a band
whose root does not show the stamp is not an arena.

`context` is a list of words that belong to the object but have no bit of
their own. The type of the object says what each of them means. A type keeps
its bases there, as a count and then that many ids; the root keeps its world
there. The count is one byte, so at most 255 words.
