# Bit map

Every bit of caps 1 to 5 and what it adds. A word is 8 bytes; *prefix*,
*words*, *size* and *end* are the parts of the object as laid out on
{doc}`../index`. A field has the colour of its family, as in {doc}`groups`.

| byte | bit | field | adds | where |
|---|---|---|---|---|
| 1 | 0 | <span class="caps-tag fam--type">type.face</span> | 8-byte Face id | prefix |
| 1 | 1 | <span class="caps-tag fam--type">type.impl</span> | 8-byte Impl id | prefix |
| 1 | 2 | <span class="caps-tag fam--size">size.short</span> | 1-byte length from gate to payload | prefix |
| 1 | 3 | <span class="caps-tag fam--size">size.long</span> | 8-byte length from gate to payload | prefix |
| 1 | 4 | <span class="caps-tag fam--payload">body.payload.short</span> | 1-byte length, then that many payload bytes | prefix, end |
| 1 | 5 | <span class="caps-tag fam--payload">body.payload.long</span> | 8-byte length, then that many payload bytes | prefix, end |
| 1 | 6 | <span class="caps-tag fam--trash">body.trash.short</span> | 1-byte length, then that many trash bytes | prefix, end |
| 1 | 7 | <span class="caps-tag fam--trash">body.trash.long</span> | 8-byte length, then that many trash bytes | prefix, end |
| 2 | 0 | <span class="caps-tag fam--identity">alloc.identity.me</span> | a word | words |
| 2 | 1 | <span class="caps-tag fam--identity">alloc.identity.prev</span> | a word | words |
| 2 | 2 | <span class="caps-tag fam--identity">alloc.identity.next</span> | a word | words |
| 2 | 3 | <span class="caps-tag fam--identity">alloc.identity.name_len</span> | 1-byte length, then that many name bytes | prefix, end |
| 2 | 4 | <span class="caps-tag fam--index">alloc.index.size</span> | a word | words |
| 2 | 5 | <span class="caps-tag fam--index">alloc.index.count</span> | a word | words |
| 2 | 6 | <span class="caps-tag fam--index">alloc.index.prev</span> | a word | words |
| 2 | 7 | <span class="caps-tag fam--index">alloc.index.next</span> | a word | words |
| 3 | 0 | <span class="caps-tag fam--bag">tree.bag.head</span> | a word | words |
| 3 | 1 | <span class="caps-tag fam--bag">tree.bag.count</span> | a word | words |
| 3 | 2 | <span class="caps-tag fam--item">tree.item.prev</span> | a word | words |
| 3 | 3 | <span class="caps-tag fam--item">tree.item.next</span> | a word | words |
| 3 | 4 | <span class="caps-tag fam--link">tree.link.parent</span> | a word | words |
| 3 | 5 | <span class="caps-tag fam--control">access.control.list</span> | a word — the {doc}`../addressing/credit` list seat | words |
| 3 | 6 | <span class="caps-tag fam--bases">inherit.bases.count</span> | a word; that many Face+Impl pairs follow the last word | words |
| 3 | 7 | <span class="caps-tag fam--reverse">inherit.reverse.count</span> | a word | words |
| 4 | 0 | <span class="caps-tag fam--face">version.face.head</span> | a word | words |
| 4 | 1 | <span class="caps-tag fam--face">version.face.count</span> | a word | words |
| 4 | 2 | <span class="caps-tag fam--face">version.face.current</span> | a word | words |
| 4 | 3 | <span class="caps-tag fam--impl">version.impl.prev</span> | a word | words |
| 4 | 4 | <span class="caps-tag fam--impl">version.impl.next</span> | a word | words |
| 4 | 5 | <span class="caps-tag fam--impl">version.impl.bind</span> | a word | words |
| 4 | 6 | <span class="caps-tag fam--hold">hold.inst.head</span> | a word | words |
| 4 | 7 | <span class="caps-tag fam--hold">hold.inst.count</span> | a word | words |
| 5 | 0 | <span class="caps-tag fam--ring">ring.inst.prev</span> | a word | words |
| 5 | 1 | <span class="caps-tag fam--ring">ring.inst.next</span> | a word | words |
| 5 | 2 | <span class="caps-tag fam--type">layout.width</span> | a word | words |
| 5 | 3 | <span class="caps-tag fam--type">layout.field.count</span> | a word; N field-id+offset pairs follow the last word | words |
| 5 | 4 | <span class="caps-tag fam--type">layout.offset</span> | a word | words |
| 5 | 5 | <span class="caps-tag fam--type">layout.ref.face</span> | a word | words |
| 5 | 6 | <span class="caps-tag fam--type">layout.ref.impl</span> | a word | words |
| 5 | 7 | <span class="caps-tag fam--type">layout.marker</span> | a word | words |
| 6 | 0 | <span class="caps-tag fam--border">band.border.weight</span> | a word | words |
| 6 | 1 | <span class="caps-tag fam--border">band.border.reserve</span> | a word | words |
| 6 | 2 | <span class="caps-tag fam--world">band.world.offset</span> | a word | words |
| 6 | 3 | <span class="caps-tag fam--world">band.world.size</span> | a word | words |
| 6 | 4 | <span class="caps-tag fam--world">band.world.mint</span> | a word | words |
| 6 | 5 | <span class="caps-tag fam--world">band.world.density</span> | a word | words |
| 6 | 6 | <span class="caps-tag fam--world">band.world.end</span> | a word | words |
| 6 | 7 | <span class="caps-tag fam--magic">magic.value</span> | a word | words |
| 7 | 0 | <span class="caps-tag fam--source">code.source.text</span> | a word | words |
| 7 | 1 | <span class="caps-tag fam--include">code.include.count</span> | a word; that many header ids follow the last word | words |
| 7 | 2 | <span class="caps-tag fam--binary">code.binary.count</span> | a word; that many arch+binary pairs follow the last word | words |
| 7 | 3 | <span class="caps-tag fam--binary">code.binary.arch</span> | a word | words |
| 7 | 4 | <span class="caps-tag fam--binary">code.binary.entry</span> | a word | words |
| 7 | 5 | <span class="caps-tag fam--alias">code.alias.count</span> | a word; that many slot+Impl pairs follow the last word | words |
| 7 | 6 | <span class="caps-tag fam--use">code.use.count</span> | a word | words |
| 7 | 7 | <span class="caps-tag fam--edition">code.edition.bind</span> | a word | words |
| 8 | 0–7 | free | | |
| 9 | 0–7 | free | | |
| 10 | 0–7 | free | | |

## The reserved names of caps 8

Three fields have their place in the grammar — named here, carried by
no image yet. A bit is named only when the door that reads it ships in
the same change; until then the named mask refuses every set bit of
caps 8, exactly as it refuses the free bits.

| byte | bit | field | adds | when |
|---|---|---|---|---|
| 8 | 0 | <span class="caps-tag fam--index">alloc.index.range.low</span> | a word — the smallest id this table serves | the per-section index round (P2): the ring walk jumps straight to the table whose range holds the id |
| 8 | 1 | <span class="caps-tag fam--index">alloc.index.range.high</span> | a word — the largest id this table serves | the per-section index round (P2), the same reader as range.low |
| 8 | 2 | <span class="caps-tag fam--tier">tier.code.word</span> | a word — 0 stream, 1 native, 2 auto | the tier round (T1): the promotion driver reads the mark and the emit lays the binary beside the stream |

Bits 3–7 of caps 8 stay 0 forever. The field paths follow the group ·
family · field law: the `alloc.index.range.*` words ride the index
table objects (the range bounds the ring walk reads), and `tier.code.word`
rides the composed Impls the promotion driver weighs.

## Known grammar, unknown bits

An old reader meets an object whose bits it does not know. The law:

- **Known caps byte, unknown bit set: refuse the object.** The
  grammar of a caps byte is part of the image; a reader that
  understands the byte rejects an object that sets a bit the reader
  does not know. `size`, when present, lets the reader skip what it
  refused — the length names where the object ends.
- **New families go into new extension bytes.** A later version adds
  fields by naming a caps byte the older image never switched on —
  caps 8, 9, … — not by filling free bits of known bytes. Free bits
  of known bytes stay 0 forever, so the old reader and the new one
  agree on every byte they both know. **Caps 5 is the one
  exception**: its bits 2–7 hold the `layout` family
  ({doc}`../../language` — *the layout caps family*), named before any
  image shipped with them set — a band that sets `layout.width` meets
  an older reader that refuses that one object (the law above), and
  every other byte keeps the forever-promise.
- **Unknown parts are local.** What a reader cannot understand it
  refuses or skips for that one object; the band as a whole needs no
  version number. The `magic` stamp names the image, and the
  extension chain caps how far the image's grammar reaches.

`type.face` and `type.impl` may both be set (Face and Impl ids in the
prefix). `short` and `long` bits (size, body lengths) come in pairs:
neither set means the field is off, exactly one means a 1-byte or an 8-byte
length, both set is undefined and refused. Every Impl always sets both
inherit bits; `inherit.bases.count` is N and the N pairs of Face id and
Impl id follow the last word. A Face never sets either inherit bit.
`code.include.count`, `code.binary.count` and `code.alias.count`
produce their ids and pairs after the last word in the same way, in bit
order: the `include` ids, then the `binary` pairs, then the `alias`
pairs. A free bit must be 0 — the named mask of a byte decides which
bits those are, and caps 5 names all eight (the `ring` and `type`
families above). Caps 6–10 need the first extension
byte. Bits of caps 11 and up are not named yet.
