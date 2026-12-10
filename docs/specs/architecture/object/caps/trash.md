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

## Trash on an object

Objects stand back to back. When room opens up behind an object that is too
small to be a hole of its own, the object takes it as trash. Here the
smallest hole is 16 bytes (a chosen minimum) and the room is 8:

```{raw} html
<div class="caps-band">
  <div class="caps-band__block caps-band__block--a" style="flex-grow: 24">
    <div class="caps-band__name">A</div>
    <div class="caps-band__size">24 bytes</div>
    <div class="caps-band__at">at 0</div>
  </div>
  <div class="caps-band__block caps-band__block--trash" style="flex-grow: 8">
    <div class="caps-band__name">trash</div>
    <div class="caps-band__size">8</div>
    <div class="caps-band__at">at 24</div>
  </div>
  <div class="caps-band__block caps-band__block--b" style="flex-grow: 40">
    <div class="caps-band__name">B</div>
    <div class="caps-band__size">40 bytes</div>
    <div class="caps-band__at">at 32</div>
  </div>
</div>
```

`A` has `trash.short` set and a trash length of 8. A walk that has read A's
size of 24 adds the trash and lands on 32, the start of `B`. Without the
length it would land on 24 and read garbage as an object.

## A hole

A larger gap is a hole: an object with trash and no payload. Its room is its
trash, and it is an object like any other, so the walk steps over it by its
size.

```{raw} html
<div class="caps-band">
  <div class="caps-band__block caps-band__block--a" style="flex-grow: 24">
    <div class="caps-band__name">A</div>
    <div class="caps-band__size">24 bytes</div>
    <div class="caps-band__at">at 0</div>
  </div>
  <div class="caps-band__block caps-band__block--hole" style="flex-grow: 48">
    <div class="caps-band__name">hole</div>
    <div class="caps-band__size">48 bytes, trash only</div>
    <div class="caps-band__at">at 24</div>
  </div>
  <div class="caps-band__block caps-band__block--b" style="flex-grow: 40">
    <div class="caps-band__name">B</div>
    <div class="caps-band__size">40 bytes</div>
    <div class="caps-band__at">at 72</div>
  </div>
</div>
```

Caps 1 of the hole has `trash.short` or `trash.long` and no payload bit. A
new object that fits is made into the hole.

Shrinking a trash length and sliding the neighbours down clears trash over
time: sliding `B` down by 8 and setting `A`'s trash length to 0 turns the
first band into 24 + 40 bytes with no waste.
