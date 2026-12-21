# Size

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
      <div class="caps-lane__group caps-lane__group--header caps-lane__group--focus caps-lane__group--span4">
        <div class="caps-lane__group-name">header</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--type caps-lane__fam--span2">
          <div class="caps-lane__fam-name">type</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">face</div>
            <div class="caps-lane__field">impl</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--size caps-lane__fam--focus caps-lane__fam--span2">
          <div class="caps-lane__fam-name">size</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">short</div>
            <div class="caps-lane__field">long</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--body caps-lane__group--span4">
        <div class="caps-lane__group-name">body</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--payload caps-lane__fam--span2">
          <div class="caps-lane__fam-name">payload</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">short</div>
            <div class="caps-lane__field">long</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--trash caps-lane__fam--span2">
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

Bits 2–3 of caps byte 1 — `size`, the other end of `header`
(with {doc}`type`). Same short/long length rule as {doc}`payload`. They sit
between type and `body`:

```
short  long
  0      0     no size field; gate to payload follows from the caps
  1      0     short: a 1-byte length in the prefix
  0      1     long: an 8-byte length in the prefix
  1      1     undefined (refused)
```

`size` is the length from the gate to the payload. A reader adds that
number to the object start and stands at the payload. Without payload the
same number is the end of the words, or of the padded prefix.

The spare prefix bytes stay. They sit at the end of the prefix, after every
small field and before the pad to words (or before the payload when there
are no words). Their count is the reserve:

```
reserve = size − occupied
```

Occupied is the header, the small fields, the pad to words, the words and
the inherit pairs. The size field itself is one of those small fields.

A reader that has no `size` field — or a writer that never writes
reserve — derives the payload start from the caps bits alone; the
`size`-less walk is the plain arithmetic of the layout. A writer that
writes reserve writes it only on an object **without pair lists**:
`inherit.bases.count` and the code counts (`include`, `binary`,
`alias`) sit after the last word, and their counts are only readable
once the words start is known — a reader of such an object takes the
payload start from the caps walk, not from a reserve. Pair-list
objects carry no spare prefix bytes; growth is an alloc, as ever.

`header.size` is this gate-to-payload length. `alloc.index.size` and
`band.world.size` are other words.

## What the spare bytes are for

The spare bytes keep the rest of the object still when a small field grows
into them: the reserve shrinks by the same amount, `size` stays the same,
and the payload (and everything behind it) does not move. When the reserve
is empty, growing the prefix means a new object and a move. Moves are cheap;
the spare is optional slack, not a second layout.

`border.reserve` on caps 6 ({doc}`groups`) is a section policy. This family
is the gate-to-payload length on caps 1.

## Against the other byte runs

| | words | size / reserve | payload |
|---|---|---|---|
| what it holds | one field of 8 bytes for each set bit | a length from gate to payload; spare prefix bytes | bytes of any shape |
| switched by | one caps bit for each word | `size.short` or `size.long` | `body.payload.short` or `body.payload.long` |
| the number | one for each set bit | `size`, 1 or 8 bytes in the prefix | `length`, 1 or 8 bytes in the prefix |
| where it stands | behind the padded prefix | size in the prefix; spare at the end of the prefix | at `size` |
| the meaning comes from | the bit: the format names the field | size: jump to payload; reserve: slack only | the type |

## A short size

An object with type.face, eight spare prefix bytes, and the payload `rxf`:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>05</b><i>0000 0101</i></span>
    </div>
    <div class="caps-bytes__cap">gate</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c1">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>15</b><i>0001 0101</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1: type.face + size.short + payload.short</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>05</b><i>low</i></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
    </div>
    <div class="caps-bytes__cap">type.face: id 5</div>
  </div>
  <div class="caps-bytes__seg fam--size">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>14</b><i>20 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">size: gate to payload</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>03</b><i>3 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">payload length</div>
  </div>
  <div class="caps-bytes__seg fam--size">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--wide"><b>··</b><i>8 spare</i></span>
    </div>
    <div class="caps-bytes__cap">reserve bytes</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>72</b><i>r</i></span>
      <span class="caps-bytes__cell"><b>78</b><i>x</i></span>
      <span class="caps-bytes__cell"><b>66</b><i>f</i></span>
    </div>
    <div class="caps-bytes__cap">payload at 20</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b></span>
    </div>
    <div class="caps-bytes__cap">pad to 24</div>
  </div>
</div>
```

1. Gate `05`: caps byte 1 exists.
2. Caps 1 `15` is bit 0, bit 2 and bit 4: `type.face`, `size.short`
   and `body.payload.short`.
3. The next 8 bytes are the Face id, 5. `14` is `size`: the payload
   starts 20 bytes after the gate.
4. Occupied before the spare is gate, caps 1, face id, size length and
   payload length: 12 bytes. Reserve is 20 − 12 = 8. The eight spare
   bytes fill that reserve. Payload `rxf` follows at 20. The object
   pads to 24.

With both size bits clear there is no size field and no spare byte. With
`size.long` the length takes 8 bytes, little endian. A gate-to-payload
length above 255 uses that long form.

## What size guarantees — and what it does not

Three kinds of stability are told apart, and only the first is a
promise of the format:

| | guaranteed? | while |
|---|---|---|
| **payload start** — the offset from gate to payload | yes | as long as the reserve holds; the writer that needs room beyond it moves the object |
| **object place** — the band offset of the gate | only loosely | while the section has room and nothing forces a move; compact and grow may relocate the object at any time |
| **field offsets** — the place of a word inside the object | **no** | a new word in front of existing ones shifts them; every reader derives the offsets anew, every time |

Field offsets are never promised. The place of a word follows from the
caps bits alone — walk the bytes, count the set bits before it — so
a reader that looks for a word today and a reader that looks after a
new word was inserted compute the offsets in the same cheap way.
Nothing in the design caches an offset: what looks like a saving
becomes a stale pointer the moment an edition adds a word. A writer
that wants stable places adds the new word behind the existing ones
or writes with reserve; that is its choice, not a promise of the
format.

## Growth is an alloc, not a field

What does not fit where it stands is made anew: `alloc_make` places a
bigger object, the contents copy, the index rebinds. That is the whole
growth story, and the band is movable precisely so that nothing ever
has to grow *into* a particular place — no slack word, no trash
spacer as a growth device, no format rule for it. Every extra
mechanism is extra code and an extra bug surface; the move already
exists.

The room a growing object finds is the section's, not the object's.
Sections of low weight stand toward the end of the band, so `temp`
works like an elastic band: objects are placed where there is room,
the section stretches toward the frontier — holes between objects,
trash behind released ones, the ordinary churn of a living section.
A compacted band re-tightens it. `border.reserve` still names a
section's wanted room, as before; the objects in it carry nothing.
