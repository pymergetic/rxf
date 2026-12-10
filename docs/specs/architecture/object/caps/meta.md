# Meta

Bits 6–7 of caps byte 1:

```
bit 6   magic      an 8-byte word after the words of the object
bit 7   context    one byte in the prefix (the count), then that many words
```

`magic` is a fixed stamp the reader can check before it trusts the rest — a
band that claims to be RXF shows the same word on objects that carry it.

`context` is the object's own bag of words: how many, then the words
themselves. A type keeps its bases there; other kinds keep whatever their
fields name. The count is one byte, so at most 255 context words.
