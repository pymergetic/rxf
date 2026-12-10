# Identity

Bits 0–3 of caps byte 3:

```
bit 0   me         word: the id of this object
bit 1   prev       word: the id before it in the circle
bit 2   next       word: the id after it in the circle
bit 3   name_len   one byte in the prefix; that many name bytes at the end
```

An id is a number, not a place. Which object has an id is read from `me`
while walking the band.

`prev` and `next` close a circle through the objects, in the order they were
made, oldest first. The root closes it: the root's `next` is the oldest
object, its `prev` the newest, and the newest object's `next` is the root.

The name is part of the object, not an object of its own. No name costs
nothing. A name has no dot: a path is names joined by dots. It is at most 255
bytes, because its length is one byte.

Shares the byte with {doc}`version`.
