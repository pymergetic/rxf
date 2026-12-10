# Architecture

RXF keeps its whole state in one band of bytes. Nothing important lives
beside that band: ids, names, free room, and code are objects in it, and a
reader that understands the object format can walk the band from the start
and know what every stretch of bytes is for.

The format is built small on purpose. First an object must describe itself —
where it ends, what fields it carries, whether room after it is trash or a
real hole. Only then do arena laws, sections by weight, and the doors that
`make` and `release` make sense. This tree follows that order.

What exists so far is the object layer:

- {doc}`object/index` — what an object is in the band
  - {doc}`object/header` — gate and extension: how far the form goes
  - {doc}`object/caps/index` — the bits that switch fields on
    - {doc}`object/caps/groups` — which bits share a byte, and the shapes
    - {doc}`object/caps/type` — type.short / type.long
    - {doc}`object/caps/payload` — payload.short / payload.long
    - {doc}`object/caps/trash` — trash.short / trash.long
    - {doc}`object/caps/meta` — magic and context
    - {doc}`object/caps/alloc` — weight, span, neighbours, reserve
    - {doc}`object/caps/acl` — allow and deny
    - {doc}`object/caps/identity` — id circle and name length
    - {doc}`object/caps/version` — ring version words
    - {doc}`object/caps/ring` — parent, prev, next
    - {doc}`object/caps/hold` — head and count of children
    - {doc}`object/caps/bit-map` — every bit of bytes 1–5

```{toctree}
:hidden:

object/index
```
