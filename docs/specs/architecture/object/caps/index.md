# Caps

Caps are the bytes in the middle of the {doc}`../header`. The gate (and its
extension) only draw the map; the caps bytes are the territory.

## Where they sit

```
 object
 ┌──────────────────────────────────────────────────────────────────────┐
 │  HEADER (map + meaning)                                              │
 │  ┌────────┬────────────┬─────────────────┬──────────────┐            │
 │  │ gate   │ [ext…]     │ caps bytes      │ [ext caps…]  │  ← map     │
 │  │ 1 byte │ optional   │ one per set bit │ optional     │            │
 │  └────────┴────────────┴─────────────────┴──────────────┘            │
 │                         │                                            │
 │                         ▼  bits inside those bytes                   │
 │  ┌──────────────────────────────────────────────────────┐            │
 │  │ prefix (type, lengths, weight) │ words │ … │ trash   │  ← body    │
 │  └──────────────────────────────────────────────────────┘            │
 └──────────────────────────────────────────────────────────────────────┘
```

Order on the wire is always left to right: **first** the presence map (gate,
then extension bytes if bit 7), **then** the caps bytes those bits named, in
number order, **then** everything the bits inside them asked for.

## How a caps byte is turned on

The gate is not a caps byte. Its bits 2–6 are switches for caps bytes 1–5:

```
 gate (byte 0)
 ┌───┬───┬───┬───┬───┬───┬───┬───┐
 │ 7 │ 6 │ 5 │ 4 │ 3 │ 2 │ 1 │ 0 │
 │ext│c5 │c4 │c3 │c2 │c1 │lk │ 1 │
 └───┴─┬─┴─┬─┴─┬─┴─┬─┴─┬─┴─┴───┴───┘
       │   │   │   │   │
       │   │   │   │   └──► caps byte 1   (only if bit 2 = 1)
       │   │   │   └──────► caps byte 2   (only if bit 3 = 1)
       │   │   └──────────► caps byte 3   (only if bit 4 = 1)
       │   └──────────────► caps byte 4   (only if bit 5 = 1)
       └──────────────────► caps byte 5   (only if bit 6 = 1)
```

An extension byte (only if gate bit 7 = 1) uses the **same** five slots; bits
0–1 stay 0 so it cannot look like a gate:

```
 extension byte k
 ┌───┬───┬───┬───┬───┬───┬───┬───┐
 │ 7 │ 6 │ 5 │ 4 │ 3 │ 2 │ 1 │ 0 │
 │nxt│ +5│ +4│ +3│ +2│ +1│ 0 │ 0 │
 └───┴─┬─┴─┬─┴─┬─┴─┬─┴─┬─┴─┴───┴───┘
       └────┴────┴────┴────┴──► caps bytes (5k+1) … (5k+5)
                                 k=1 → bytes 6…10,  k=2 → 11…15, …
```

Inside a present caps byte, each set bit turns one field on (see the pages
below). No bit → no field.

## Samples

### Gate only — no caps

```
bytes:  01
        └─ gate = 0000 0001   bit 0 only → no caps bytes at all
```

### Caps byte 1 only (typical value shape)

```
bytes:  05   05
        │    └─ caps 1 = 0000 0101   type.short + payload
        └─ gate = 0000 0101   bits 0 and 2 → exactly one caps byte follows
```

```
 wire:   [ gate ][ caps1 ][ type ][ … ]
           05      05       …
```

### Caps bytes 1 and 2 (type + alloc)

List / module shapes also need caps 3–4 (identity / version / ring / hold);
see {doc}`groups`. This sample is only the first two caps bytes:

```
bytes:  0D   05   0F
        │    │    └─ caps byte 2   alloc (+ optional acl)
        │    └─ caps byte 1   type.short + payload
        └─ gate = 0000 1101   bits 0, 2, 3 → caps 1 then caps 2
```

```
 wire:   [ gate ][ caps1 ][ caps2 ][ prefix / words … ]
           0D      05       0F
```

### With a gate extension — caps byte 1 and caps byte 6

Gate bit 7 on → extension byte comes **before** any caps content. Extension
`04` is `0000 0100`: bit 2 set → caps byte 6. Gate `85` is `1000 0101`: bit 7
+ bit 2 + bit 0 → extension follows, and caps byte 1 is wanted too.

```
bytes:  85   04   05   ..
        │    │    │    └─ … later: whatever caps byte 6 contains
        │    │    └─ caps byte 1   (first set bit in the whole map)
        │    └─ ext  = 0000 0100   → names caps byte 6
        └─ gate = 1000 0101        → ext follows; names caps byte 1
```

```
 map bits in order:   gate.c1  +  ext.c6
 wire order:          [ gate ][ ext ][ caps1 ][ caps6 ][ body … ]
                        85      04     05      ..
```

The caps **bytes** always trail the whole map. Never: gate, caps1, then
extension. Extension is part of the map, not part of the caps content.

### Locked, caps 1–2, one extension naming caps 6 and 7

```
 gate  = 1000 1111 = 8F     bit7 ext, bits 2–3 caps1–2, bit1 lock, bit0
 ext   = 0000 1100 = 0C     bits 2–3 → caps 6 and 7
 caps1 = …
 caps2 = …
 caps6 = …
 caps7 = …
```

```
 wire:   [ 8F ][ 0C ][ caps1 ][ caps2 ][ caps6 ][ caps7 ][ body … ]
           │     │
           │     └─ map continued
           └─ map start (locked)
```

Under caps:

- {doc}`groups` — which bits share a byte, and the shapes that use them
- {doc}`type` — type.short / type.long
- {doc}`payload` — payload.short / payload.long
- {doc}`trash` — trash.short / trash.long; holes are trash without payload
- {doc}`meta` — magic and context
- {doc}`alloc` — weight, span, neighbours, reserve
- {doc}`acl` — allow and deny
- {doc}`identity` — id circle and name length
- {doc}`version` — ring version words for readers and writers
- {doc}`ring` — parent, prev, next in a holder's ring
- {doc}`hold` — head and count of children
- {doc}`bit-map` — every bit of bytes 1–5

