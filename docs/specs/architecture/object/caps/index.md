# Caps

A caps byte is a row of eight switches. A set bit turns one field on in the
object; a clear bit adds nothing. A caps byte the header does not name adds
nothing either, so bits that belong together share a byte, and a whole group
costs no byte when it is off.

The {doc}`../header` says which caps bytes exist. This section says what the
bits inside them switch:

- {doc}`groups` — which fields share a byte, and the shapes that use them
- {doc}`type`, {doc}`payload`, {doc}`trash`, {doc}`context` — caps byte 1
- {doc}`acl`, {doc}`magic` — caps byte 3, in front of and behind the tree words
- {doc}`version` — caps byte 2
- {doc}`bit-map` — every bit, and what it adds

The other four families, `alloc`, `identity`, `ring` and `hold`, say where an
object stands, which one it is, and where it hangs. They address objects, and
have their own section: {doc}`../addressing/index`.

Some fields come as a pair of bits, `short` and `long`: the field is 1 byte
or 8 bytes wide in the prefix. Neither bit set means the field is off; both
set is undefined and refused.

## Samples

Bytes as they stand in the object, left to right.

A gate alone:

```
01
└─ gate: bit 0 only, no caps byte
```

Caps byte 1 with a short type and a short payload:

```
05   05
│    └─ caps 1 = 0000 0101   type.short + payload.short
└─ gate  = 0000 0101         bit 2: caps byte 1 exists

[ gate ][ caps1 ][ type, payload length ][ payload bytes … ]
```

Caps bytes 1 and 4, with four alloc fields. A caps byte that is not named
is skipped, so caps 4 follows caps 1 directly:

```
25   05   0F
│    │    └─ caps 4 = 0000 1111   alloc.size, count, prev, next
│    └─ caps 1 = 0000 0101        type.short + payload.short
└─ gate  = 0010 0101              bits 2, 5: caps bytes 1 and 4

[ gate ][ caps1 ][ caps4 ][ small fields ][ words … ]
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
payload
trash
context
magic
acl
version
bit-map
```
