# Caps

A caps byte is a row of eight switches. A set bit turns one field on in the
object; a clear bit adds nothing. A caps byte the header does not name adds
nothing either, so bits that belong together share a byte, and a whole group
costs no byte when it is off.

The {doc}`../header` says which caps bytes exist. This section says what the
bits inside them switch:

- {doc}`groups` — which fields share a byte, and the shapes that use them
- the group `header` ({doc}`type`, {doc}`size`) and the group
  `body` ({doc}`payload`, {doc}`trash`) — caps byte 1
- {doc}`acl` — caps byte 3, group `access` (`access.control.list`), behind tree —
  one reading is the {doc}`../addressing/credit` list seat (attribution)
- {doc}`inherit` — caps byte 3 bits 6–7 (`inherit.bases.count`, `inherit.reverse.count`)
- {doc}`magic` — caps byte 6 (first extension), the third family of
  `band` (beside border and world)
- {doc}`version` — caps byte 4 (`version.face.*`, `version.impl.*`)
- {doc}`hold` — caps byte 4 bits 6–7 (`hold.inst.head`, `hold.inst.count`)
- {doc}`ring` — caps byte 5 bits 0–1 (`ring.inst.prev`, `next`); bits 2–7
  carry the `layout` family (`layout.width`, `layout.field.count`,
  `layout.offset`, `layout.ref.face`, `layout.ref.impl`, `layout.marker` —
  {doc}`../../language` names them)
- {doc}`code` — caps byte 7, all eight bits (first extension): `code.source.text`, `code.include.count`, `code.binary.count`, `code.binary.arch`, `code.binary.entry`, `code.alias.count`, `code.use.count`, `code.edition.bind`
- {doc}`bit-map` — every bit, and what it adds

The other families say where an object stands, which one it is, and where it
hangs. Caps byte 2 holds the group `alloc` — ends `alloc.identity`,
`alloc.index`. Caps byte 3 holds `tree` —
ends `tree.bag`, `tree.item`, `tree.link` — `access`
(`access.control.list`) — and `inherit.bases.count` /
`inherit.reverse.count`. Caps byte 4 holds `version.face`
(`head`, `count`, `current`) and `version.impl` (`prev`, `next`, `bind`),
then `hold.inst.head` and `hold.inst.count`. Caps byte 5 holds
`ring.inst.prev` and `ring.inst.next` — the everyday words, no
extension needed — and, once the language lands, the `layout`
family (`layout.width`, `layout.field.count` on a type Impl;
`layout.offset`, `layout.ref.face`, `layout.ref.impl`, `layout.marker` on a
field object). The first extension byte switches caps 6 (the group
`band`: `border`, `world`, `magic`) and caps 7, the group `code`:
`code.source.text`,
`code.include.count` and `code.binary.count` on a function Impl,
`code.alias.count` on an intrinsic Impl, and on the members
`code.binary.arch`, `code.binary.entry`, `code.use.count` — the run
count that keeps a used object alive — and `code.edition.bind`, the way
back to the Impl. Only code objects and the root pay the
extension.
Caps byte 1 holds two
reusable groups: `header` (type + size) and `body` (live
bytes + trash). Addressing families have their own section:
{doc}`../addressing/index`.

`type.face` and `type.impl` may both be on. Length pairs (`short` / `long`
on size and body) are different: neither set means off; both set is
undefined and refused.

## Samples

Bytes as they stand in the object, left to right.

A gate alone:

```
01
└─ gate: bit 0 only, no caps byte
```

Caps byte 1 with a Face and a short payload:

```
05   11
│    └─ caps 1 = 0001 0001   type.face + body.payload.short
└─ gate  = 0000 0101         bit 2: caps byte 1 exists

[ gate ][ caps1 ][ face id, payload length ][ payload bytes … ]
```

Caps bytes 1 and 2, with four alloc fields beside identity (identity bits
clear in this sample):

```
0D   11   F0
│    │    └─ caps 2 = 1111 0000   index.size, count, prev, next
│    └─ caps 1 = 0001 0001        type.face + body.payload.short
└─ gate  = 0000 1101              bits 2, 3: caps bytes 1 and 2

[ gate ][ caps1 ][ caps2 ][ small fields ][ words … ]
```

Caps byte 1 and, through the extension, caps byte 6:

```
85   04   05   xx
│    │    │    └─ caps 6
│    │    └─ caps 1
│    └─ extension = 0000 0100      bit 2: caps byte 6
└─ gate  = 1000 0101               bit 7: extension; bit 2: caps byte 1

[ gate ][ extension ][ caps1 ][ caps6 ][ … ]
```

The whole map, gate and extension, comes first. Only then come the caps
bytes it names, in number order.

Locked, caps bytes 1 and 2, and an extension for caps 6 and 7:

```
8F   0C   05   0F   xx   xx
│    │    │    │    └────┴─ caps 6, caps 7
│    │    │    └─ caps 2
│    │    └─ caps 1
│    └─ extension = 0000 1100      bits 2, 3: caps bytes 6 and 7
└─ gate  = 1000 1111               extension, caps 2, caps 1, lock, anchor
```

```{toctree}
:hidden:

groups
type
size
payload
trash
magic
acl
inherit
version
hold
ring
code
use
bit-map
```
