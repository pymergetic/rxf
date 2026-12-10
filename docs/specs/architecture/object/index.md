# Object

An object is a run of bytes that says what it is before any reader knows its
kind. There is no per-type struct in the band and no parallel schema beside
it: byte 0 is the gate, the gate names the caps bytes (and an optional
extension of that map), and each caps bit switches a field. One layout law
turns those bits into places — prefix, words, context, payload, name, then
optional trash — so C, C++, and Python read the same arithmetic.

Two pages split that cleanly. The header is the map of the form: which caps
bytes exist, the lock, whether more caps bytes follow, and whether trash or
extension caps hang off the end. The caps page is the meaning of the bits
inside those bytes — type, payload, trash, meta, alloc, acl, identity,
version, ring, hold, and the rest — including how a hole is just an object
with trash and no payload, and how a gap too small for a hole becomes trash
on its neighbour instead.

What exists so far under object:

- {doc}`header` — gate and extension: how far the form goes
- {doc}`caps/index` — the bits that switch fields on
  - {doc}`caps/groups` — which bits share a byte, and the shapes
  - {doc}`caps/type` — type.short / type.long
  - {doc}`caps/payload` — payload.short / payload.long
  - {doc}`caps/trash` — trash.short / trash.long
  - {doc}`caps/meta` — magic and context
  - {doc}`caps/alloc` — weight, span, neighbours, reserve
  - {doc}`caps/acl` — allow and deny
  - {doc}`caps/identity` — id circle and name length
  - {doc}`caps/version` — ring version words
  - {doc}`caps/ring` — parent, prev, next
  - {doc}`caps/hold` — head and count of children
  - {doc}`caps/bit-map` — every bit of bytes 1–5

```{toctree}
:hidden:

header
caps/index
caps/groups
caps/type
caps/payload
caps/trash
caps/meta
caps/alloc
caps/acl
caps/identity
caps/version
caps/ring
caps/hold
caps/bit-map
```
