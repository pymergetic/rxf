# Caps

A caps byte is a row of eight switches. A set bit turns one field on in the
object; a clear bit adds nothing. A caps byte the header does not name adds
nothing either, so bits that belong together share a byte, and a whole group
costs no byte when it is off.

The {doc}`../header` says which caps bytes exist. This section says what the
bits inside them switch:

- {doc}`groups` — which fields share a byte, and the shapes that use them
- the group `header[object]` ({doc}`type`, {doc}`reserve`) and the group
  `body[object]` ({doc}`payload`, {doc}`trash`) — caps byte 1
- {doc}`acl` — caps byte 3, in front of the tree words
- {doc}`magic` — caps byte 6 (first extension), beside `band[world]`
  (border, world)
- {doc}`version` — caps byte 4, group `version[face]` (hub, rev, bind)
- {doc}`bit-map` — every bit, and what it adds

The other families say where an object stands, which one it is, and where it
hangs. Caps byte 2 holds the group `alloc[arena]` — ends `alloc.identity`,
`alloc.index`. Caps byte 3 holds `acl` and the group `tree[module]` — ends
`tree.bag`, `tree.item`, `tree.link`. Caps byte 4 holds `version[face]` —
ends `version.hub`, `version.rev`, `version.bind`. Caps byte 1 holds two
reusable groups: `header[object]` (type + reserve) and `body[object]` (live
bytes + trash). Addressing families have their own section:
{doc}`../addressing/index`.

`type.face` and `type.impl` may both be on. Length pairs (`short` / `long`
on reserve and body) are different: neither set means off; both set is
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
reserve
payload
trash
magic
acl
version
bit-map
```
