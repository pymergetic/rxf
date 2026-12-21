# Trash

```{raw} html
<div class="caps-lane caps-lane--focus">
  <div class="caps-lane__row caps-lane__row--head">
    <div class="caps-lane__label">bit</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__index">0</div>
      <div class="caps-lane__index">1</div>
      <div class="caps-lane__index">2</div>
      <div class="caps-lane__index">3</div>
      <div class="caps-lane__index">4</div>
      <div class="caps-lane__index">5</div>
      <div class="caps-lane__index">6</div>
      <div class="caps-lane__index">7</div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c1">caps 1</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--header caps-lane__group--span4">
        <div class="caps-lane__group-name">header</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--type caps-lane__fam--span2">
          <div class="caps-lane__fam-name">type</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">face</div>
            <div class="caps-lane__field">impl</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--size caps-lane__fam--span2">
          <div class="caps-lane__fam-name">size</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">short</div>
            <div class="caps-lane__field">long</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--body caps-lane__group--focus caps-lane__group--span4">
        <div class="caps-lane__group-name">body</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--payload caps-lane__fam--span2">
          <div class="caps-lane__fam-name">payload</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">short</div>
            <div class="caps-lane__field">long</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--trash caps-lane__fam--focus caps-lane__fam--span2">
          <div class="caps-lane__fam-name">trash</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">short</div>
            <div class="caps-lane__field">long</div>
          </div>
        </div>
      </div>
      </div>
    </div>
  </div>
</div>
```

Bits 6–7 of caps byte 1 — `body.trash`, the other end of `body`.
Same short/long rule as {doc}`type`. They sit after {doc}`payload`.

```
short  long
  0      0     no trash
  1      0     short: a 1-byte length in the prefix, then that many garbage bytes after the object
  0      1     long: an 8-byte length in the prefix, then that many garbage bytes after the object
  1      1     undefined (refused)
```

The trash is not payload and not part of what the object says, but the walk
of the band counts it: the next object starts where the trash ends.

## body.payload and body.trash

Both are ends of `body`: bytes counted by a length in the prefix.
They are easy to mix up. They are different things:

| | body.payload | body.trash |
|---|---|---|
| bits | `body.payload.short` / `body.payload.long` | `body.trash.short` / `body.trash.long` |
| the bytes are | the object's data | waste behind the object |
| they stand | at the end of the object, inside it | right after the object |
| read by | whoever reads the object | nobody |
| part of the object's own size | yes | no |

The object's own size is what its caps give: prefix (with spare), words,
payload, name, padded to a multiple of 8. `header.size` is the length from
the gate to the payload. A walk of the band adds the trash and lands
on the next object.

## How a trash object is built

The trash is not stored in the object. The object ends where its caps say it
ends, padded to a multiple of 8, and the trash starts right there. All the
object holds is the length.

### An object with payload and trash

The string `rxf` with 8 bytes of trash behind it. The prefix holds three small
fields, here in the order of their bits: type, payload length, trash length
(size bits are off).

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__group caps-bytes__group--object" data-label="the object: 16 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--gate">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>05</b><i>0000 0101</i></span>
      </div>
      <div class="caps-bytes__cap">gate</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--c1">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>51</b><i>0101 0001</i></span>
      </div>
      <div class="caps-bytes__cap">caps 1</div>
    </div>
    <div class="caps-bytes__seg fam--type">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>17</b><i>low</i></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
      </div>
      <div class="caps-bytes__cap">type.face: id 23</div>
    </div>
    <div class="caps-bytes__seg fam--payload">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>03</b><i>3 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">payload length</div>
    </div>
    <div class="caps-bytes__seg fam--trash">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>08</b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">trash length</div>
    </div>
    <div class="caps-bytes__seg fam--payload">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>72</b><i>r</i></span>
        <span class="caps-bytes__cell"><b>78</b><i>x</i></span>
        <span class="caps-bytes__cell"><b>66</b><i>f</i></span>
      </div>
      <div class="caps-bytes__cap">payload</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b></span>
      </div>
      <div class="caps-bytes__cap">pad to 16</div>
    </div>
  </div>
  <div class="caps-bytes__group caps-bytes__group--trash" data-label="its trash: 8 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--garbage">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>xx</b></span>
        <span class="caps-bytes__cell"><b>xx</b></span>
        <span class="caps-bytes__cell"><b>xx</b></span>
        <span class="caps-bytes__cell"><b>xx</b></span>
        <span class="caps-bytes__cell"><b>xx</b></span>
        <span class="caps-bytes__cell"><b>xx</b></span>
        <span class="caps-bytes__cell"><b>xx</b></span>
        <span class="caps-bytes__cell"><b>xx</b></span>
      </div>
      <div class="caps-bytes__cap">garbage, never read</div>
    </div>
  </div>
</div>
```

1. Gate `05`: caps byte 1 exists.
2. Caps 1 `51` is bit 0, bit 4 and bit 6: `type.face`, `body.payload.short` and
   `body.trash.short`.
3. The next 8 bytes are the Face id, 23 (`string`). `03` is the payload
   length and `08` the trash length. Prefix is gate, caps 1, face, lengths:
   12 bytes.
4. The payload `rxf` follows: 3 bytes. Prefix and payload are 15 bytes,
   padded to 16.
5. The trash starts at byte 16: 8 bytes that nobody reads.

The object is 16 bytes, with its trash 24 together. The next object starts
there.

### The trash object

A hole is an object that is nothing but trash. Caps 1 has only a trash bit:
no type, no payload. The length is all it says, and the rest of its room is
the trash.

A hole of 48 bytes:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__group caps-bytes__group--object" data-label="the object: 8 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--gate">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>05</b><i>0000 0101</i></span>
      </div>
      <div class="caps-bytes__cap">gate</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--c1">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>40</b><i>0100 0000</i></span>
      </div>
      <div class="caps-bytes__cap">caps 1</div>
    </div>
    <div class="caps-bytes__seg fam--trash">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>28</b><i>40 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">trash length</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b><i>×5</i></span>
      </div>
      <div class="caps-bytes__cap">pad to 8</div>
    </div>
  </div>
  <div class="caps-bytes__group caps-bytes__group--trash" data-label="its trash: 40 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--garbage">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--wide"><b>xx …</b><i>40 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">garbage, never read</div>
    </div>
  </div>
</div>
```

1. Gate `05` and caps 1 `40`: bit 6 only, `body.trash.short`.
2. `28` is 40, the trash length.
3. The object is 3 bytes of prefix, padded to 8. The trash is the other 40.
   Together they are the 48 bytes of the hole, and the walk steps over all of
   them at once.

A new object that fits is made into the hole: it overwrites these bytes with
its own object, and whatever of the room is left over becomes a smaller hole
or, if it is too small for one, trash on the new object.

### Side by side

| | object with payload and trash | trash object (hole) |
|---|---|---|
| caps 1 | type.face, payload, trash: `51` | trash only: `40` |
| prefix | gate, caps, face id, payload length, trash length: 12 bytes | gate, caps, trash length: 3 bytes |
| payload | `rxf`, the content, inside the object | none |
| the object itself | 16 bytes: prefix, payload, pad | 8 bytes: the prefix, padded |
| trash | 8 bytes of waste behind it | 40 bytes: all the room it has |
| what it is | a live object with waste behind it | room, with no content |
| what happens to the trash | cleared by shrinking its length and sliding the neighbours | the room is given to a new object |

## Giving up bytes without moving anything

A neighbour never has to move because an object gave up bytes. Two moves keep
everything in place, and both only rewrite the first bytes of the object.

### Payload becomes trash

`body.payload.short` and `body.payload.long` have the same widths as `body.trash.short` and
`body.trash.long`. When size bits are off and the object has no trash yet, the
payload length is the only length after the type, so it stands where a trash
length would. Clear the payload bit, set the trash bit of the same width, and
write the new length into the same byte. The payload bytes stay where they
are; they are trash now.

An object with a 20-byte payload, and the same object after it gave the
payload up:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__group caps-bytes__group--object" data-label="before: 32 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--gate">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>05</b></span>
      </div>
      <div class="caps-bytes__cap">gate</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--c1">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>11</b><i>0001 0001</i></span>
      </div>
      <div class="caps-bytes__cap">caps 1</div>
    </div>
    <div class="caps-bytes__seg fam--type">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>17</b><i>low</i></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
      </div>
      <div class="caps-bytes__cap">type.face: id 23</div>
    </div>
    <div class="caps-bytes__seg fam--payload">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>14</b><i>20 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">payload length</div>
    </div>
    <div class="caps-bytes__seg fam--payload">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--wide"><b>…</b><i>20 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">payload</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b></span>
      </div>
      <div class="caps-bytes__cap">pad to 32</div>
    </div>
  </div>
</div>

<div class="caps-bytes">
  <div class="caps-bytes__group caps-bytes__group--object" data-label="after: the object, 16 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--gate">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>05</b></span>
      </div>
      <div class="caps-bytes__cap">gate</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--c1">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>41</b><i>0100 0001</i></span>
      </div>
      <div class="caps-bytes__cap">caps 1</div>
    </div>
    <div class="caps-bytes__seg fam--type">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>17</b><i>low</i></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b></span>
        <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
      </div>
      <div class="caps-bytes__cap">type.face: id 23</div>
    </div>
    <div class="caps-bytes__seg fam--trash">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>10</b><i>16 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">trash length</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b><i>×5</i></span>
      </div>
      <div class="caps-bytes__cap">pad to 16</div>
    </div>
  </div>
  <div class="caps-bytes__group caps-bytes__group--trash" data-label="its trash: 16 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--garbage">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--wide"><b>xx …</b><i>16 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">the old payload, never read</div>
    </div>
  </div>
</div>
```

1. Caps 1 goes from `11` to `41`: bit 4 (`body.payload.short`) is cleared, bit 6
   (`body.trash.short`) is set. The gate stays, and so does the Face.
2. The length byte stays right after the face id and now means trash: 20
   becomes 16. The trash starts at the end of the padded object, byte 16, so
   its length is the old size minus 16.
3. The object is 16 bytes and its trash 16: still 32 together, so the next
   object does not move.

This needs the payload to be the last part of the object, because the trash
starts right behind the object. The order of the parts puts the name behind the
payload ({doc}`../index`); an object with a name cannot give up its payload this
way.

### An object becomes a hole

A deleted object is turned into the trash object from above, in place: write
gate `05`, caps 1 `40` and the trash length over its first bytes, and clear
the padding behind them. The hole is as big as the object was, and the walk
steps over it as before. The old fields behind the new prefix are trash.

The object above, deleted:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__group caps-bytes__group--object" data-label="the hole: 8 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--gate">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>05</b></span>
      </div>
      <div class="caps-bytes__cap">gate</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--c1">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>40</b><i>0100 0000</i></span>
      </div>
      <div class="caps-bytes__cap">caps 1</div>
    </div>
    <div class="caps-bytes__seg fam--trash">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>10</b><i>16 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">trash length</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b><i>×5</i></span>
      </div>
      <div class="caps-bytes__cap">pad to 8</div>
    </div>
  </div>
  <div class="caps-bytes__group caps-bytes__group--trash" data-label="its trash: 16 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--garbage">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--wide"><b>xx …</b><i>16 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">the old fields and payload, never read</div>
    </div>
  </div>
</div>
```

The trash length is the old size minus the 8 bytes of the hole: 24 − 8 = 16. A
size above 263 does not fit a 1-byte length; the hole then uses `body.trash.long`,
its prefix is 10 bytes, padded to 16, and the trash is the old size minus 16.

An object is unlinked from its item ring and bag before its bytes are turned
into a hole; this page is about the bytes only.

## Trash on an object

Objects stand back to back. When room opens up behind an object that is too
small to be a hole of its own, the object takes it as trash. This is the last
resort: a trash bit the object did not have before adds a length byte to its
prefix, and that can push the words behind it. The two moves above do not. Here the
smallest hole is 16 bytes (a chosen minimum) and the room is 8:

```{raw} html
<div class="caps-band">
  <div class="caps-band__block caps-band__block--a" style="flex-grow: 8">
    <div class="caps-band__name">A</div>
    <div class="caps-band__size">8 bytes</div>
    <div class="caps-band__at">at 0</div>
  </div>
  <div class="caps-band__block caps-band__block--trash" style="flex-grow: 8">
    <div class="caps-band__name">trash</div>
    <div class="caps-band__size">8</div>
    <div class="caps-band__at">at 8</div>
  </div>
  <div class="caps-band__block caps-band__block--b" style="flex-grow: 40">
    <div class="caps-band__name">B</div>
    <div class="caps-band__size">40 bytes</div>
    <div class="caps-band__at">at 16</div>
  </div>
</div>
```

`A` is the object from above. A walk that has read A's size of 8 adds its
trash length and lands on 16, the start of `B`. Without the length it would
land on 8 and read garbage as an object.

## Trash as a hole

A gap that is big enough becomes a hole, the trash object from above, and
the walk steps over it by its size like over any other object.

```{raw} html
<div class="caps-band">
  <div class="caps-band__block caps-band__block--a" style="flex-grow: 8">
    <div class="caps-band__name">A</div>
    <div class="caps-band__size">8 bytes</div>
    <div class="caps-band__at">at 0</div>
  </div>
  <div class="caps-band__block caps-band__block--hole" style="flex-grow: 48">
    <div class="caps-band__name">hole</div>
    <div class="caps-band__size">48 bytes, trash only</div>
    <div class="caps-band__at">at 8</div>
  </div>
  <div class="caps-band__block caps-band__block--b" style="flex-grow: 40">
    <div class="caps-band__name">B</div>
    <div class="caps-band__size">40 bytes</div>
    <div class="caps-band__at">at 56</div>
  </div>
</div>
```

Shrinking a trash length and sliding the neighbours down clears trash over
time: sliding `B` down by 8 and setting `A`'s trash length to 0 turns the
first band into 8 + 40 bytes with no waste.
