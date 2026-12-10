# Alloc

Bits 0–4 of caps byte 2 — where an object stands in the band, and how the
band is ordered:

```
bit 0   weight    one byte in the prefix: the weight class, 0 to 255
bit 1   span      word: the size of the object in bytes
bit 2   prev      word: position of the object before it
bit 3   next      word: position of the object after it
bit 4   reserve   word: the free room wanted in front of a border
```

Bit 5 is free (must be 0). {doc}`acl` sits on bits 6–7.

Positions are bytes from the start of the band. They are not ids: an id
({doc}`identity`, {doc}`ring`) stays the same when an object moves.

The band is sorted by weight. A border is an object that ends a section; the
part of the band between two borders is a section. A high weight is never the
child of a lower one.

`reserve` is carried by the border: the free room wanted in front of it, in
percent of the used size of the section, so that the section can grow without
allocating again and again. The border's `prev` points to the last object of
its section; the free room is the border's position minus the end of that
object.
