# ACL

Bits 6–7 of caps byte 2, behind {doc}`alloc`:

```
bit 6   allow    word: who may read or write the object
bit 7   deny     word: who is refused, and why
```

The format fixes the two places, not what the numbers mean: a mask, an owner
id and a capability table all fit. An object that does not need access
control carries neither word.
