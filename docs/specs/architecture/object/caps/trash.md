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
      <div class="caps-lane__fam caps-lane__fam--type caps-lane__fam--span2">
        <div class="caps-lane__fam-name">type</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">short</div>
          <div class="caps-lane__field">long</div>
        </div>
      </div>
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
      <div class="caps-lane__fam caps-lane__fam--meta caps-lane__fam--span2">
        <div class="caps-lane__fam-name">meta</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">magic</div>
          <div class="caps-lane__field">context</div>
        </div>
      </div>
    </div>
  </div>
</div>
```

Bits 4–5 of caps byte 1: two fields, same rule as {doc}`type`.

```
short  long
  0      0     no trash
  1      0     short: a 1-byte length in the prefix, then that many garbage bytes after the object
  0      1     long: an 8-byte length in the prefix, then that many garbage bytes after the object
  1      1     undefined (refused)
```

The trash is part of the object's size, not payload. Whoever walks the band
steps over it: the next object starts where the trash ends.

## How a trash object is built

The trash is not stored in the object. The object ends where its caps say it
ends, padded to a multiple of 8, and the trash starts right there. All the
object holds is the length.

An object that has only a type, and 8 bytes of trash behind it:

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
        <span class="caps-bytes__cell"><b>11</b><i>0001 0001</i></span>
      </div>
      <div class="caps-bytes__cap">caps 1</div>
    </div>
    <div class="caps-bytes__seg fam--type">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>05</b><i>id 5</i></span>
      </div>
      <div class="caps-bytes__cap">type</div>
    </div>
    <div class="caps-bytes__seg fam--trash">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>08</b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">trash length</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b><i>×4</i></span>
      </div>
      <div class="caps-bytes__cap">pad to 8</div>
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
2. Caps 1 `11` is bit 0 and bit 4: `type.short` and `trash.short`.
3. `05` is the type id, `08` the trash length: 8 bytes follow the object.
4. The prefix is 4 bytes, padded to 8. That is the whole object. The 8 bytes
   of trash start at byte 8, and whatever they hold is of no interest to
   anybody.

The size of the object with its trash is 8 + 8 = 16 bytes. The next object
starts there.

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
        <span class="caps-bytes__cell"><b>10</b><i>0001 0000</i></span>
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

1. Gate `05` and caps 1 `10`: bit 4 only, `trash.short`.
2. `28` is 40, the trash length.
3. The object is 3 bytes of prefix, padded to 8. The trash is the other 40.
   Together they are the 48 bytes of the hole, and the walk steps over all of
   them at once.

A new object that fits is made into the hole: it overwrites these bytes with
its own object, and whatever of the room is left over becomes a smaller hole
or, if it is too small for one, trash on the new object.

## Trash on an object

Objects stand back to back. When room opens up behind an object that is too
small to be a hole of its own, the object takes it as trash. Here the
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
