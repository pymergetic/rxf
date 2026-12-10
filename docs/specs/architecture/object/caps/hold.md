# Hold

Bits 4–5 of caps byte 4 — the parent's view of its ring:

```
bit 4   head     word: id of the first child (0: empty)
bit 5   count    word: how many children the ring holds
```

Bits 6–7 are free (must be 0).

`head` is where a walker starts. New children join at the tail; the head
moves only when the first child itself leaves. `count` is a cache the parent
answers without walking the ring — whoever pushes or unhooks keeps it in
step with the truth on the children's {doc}`ring` words.
