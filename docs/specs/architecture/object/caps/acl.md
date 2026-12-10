# ACL

Bits 6–7 of caps byte 2:

```
bit 6   allow    word: who may read or write this object
bit 7   deny     word: who is refused, and why
```

The pair is the foothold for access, not the policy itself. How `allow` and
`deny` are read — a bitmask, an owner id, a capability table — is the
carrier's. The object only keeps the two words.
