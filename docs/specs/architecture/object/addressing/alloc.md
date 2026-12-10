# Alloc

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
    <div class="caps-lane__label caps-lane__label--c4">caps 4</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--alloc caps-lane__fam--focus caps-lane__fam--span4">
        <div class="caps-lane__fam-name">alloc</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">span</div>
          <div class="caps-lane__field">prev</div>
          <div class="caps-lane__field">next</div>
          <div class="caps-lane__field">reserve</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--arena caps-lane__fam--span2">
        <div class="caps-lane__fam-name">arena</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">offset</div>
          <div class="caps-lane__field">size</div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
</div>
```

Bits 0–5 of caps byte 4: where an object stands in the band, how the band is
ordered, and how big the band is.

```
bit 0   span      word: the size of the object in bytes
bit 1   prev      word: position of the object before it
bit 2   next      word: position of the object after it
bit 3   reserve   word: the free room wanted in front of a border
bit 4   offset    word: the physical address of the first byte of the arena
bit 5   size      word: the size of the arena in bytes
```

Bits 6–7 are free (must be 0). Only the root and the borders carry the first
four words; every other object has none. The last two, the `arena` words,
belong to the root alone.

A **position** is a number of bytes from the start of the band. It is not an
id: an id ({doc}`identity`) stays the same when an object moves, a position
is rewritten. Position is the first of the three ways an object is addressed
({doc}`index`).

## Positions

Three objects, back to back. The root carries the alloc words:

```{raw} html
<div class="caps-band">
  <div class="caps-band__block" style="flex-grow: 128">
    <div class="caps-band__name">root</div>
    <div class="caps-band__size">id 0, 128 bytes</div>
    <div class="caps-band__at">at 0</div>
  </div>
  <div class="caps-band__block caps-band__block--a" style="flex-grow: 96">
    <div class="caps-band__name">pymergetic</div>
    <div class="caps-band__size">id 1, 96 bytes</div>
    <div class="caps-band__at">at 128</div>
  </div>
  <div class="caps-band__block caps-band__block--b" style="flex-grow: 88">
    <div class="caps-band__name">rxf</div>
    <div class="caps-band__size">id 2, 88 bytes</div>
    <div class="caps-band__at">at 224</div>
  </div>
</div>
<div class="caps-objs">
  <div class="caps-obj">
    <div class="caps-obj__head">
      <span class="caps-id">0</span>
      <span class="caps-obj__name">root</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--alloc">
        <span class="caps-obj__field">alloc.span</span>
        <span class="caps-obj__value">128</span>
      </div>
      <div class="caps-obj__row fam--alloc">
        <span class="caps-obj__field">alloc.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--alloc">
        <span class="caps-obj__field">alloc.next</span>
        <span class="caps-obj__value"><span class="caps-pos caps-pos--a">128</span></span>
      </div>
      <div class="caps-obj__row fam--arena">
        <span class="caps-obj__field">arena.offset</span>
        <span class="caps-obj__value">0x40000000</span>
      </div>
      <div class="caps-obj__row fam--arena">
        <span class="caps-obj__field">arena.size</span>
        <span class="caps-obj__value">4096</span>
      </div>
    </div>
  </div>
</div>
```

1. `span` is 128: the root is 128 bytes long, so the next object begins 128
   bytes after the root begins.
2. `prev` is 0: nothing stands before the root.
3. `next` is the position 128: where `pymergetic` begins. A reader that
   wants it jumps there; it does not have to walk. The badge has the colour
   of the block it points at.
4. `arena.offset` is 0x40000000: the first byte of the arena, the byte where
   the root begins, lies at this physical address. `arena.size` is 4096: the
   arena is 4096 bytes. A position is counted from the first byte, so the
   object at position 128 lies at the physical address 0x40000080.

A position is only good until something moves. Whoever holds one across a
write holds a number that may now point into another object; ids do not have
that problem.

## A border and its reserve

The band is sorted by weight. A **border** is an object that ends a section
and holds the weight of it: the part of the band between two borders is a
section, and every object in it has the weight of its border. An object of a
heavy section is never the child of an object of a lighter one.

Free room in front of a border lets its section grow without allocating
again and again. Two things are told apart: the **reserve** is the wanted
size of that room, a word on the border; the **room** is what is actually
there, and follows from the positions.

```{raw} html
<div class="caps-band">
  <div class="caps-band__block caps-band__block--c" style="flex-grow: 80">
    <div class="caps-band__name">X</div>
    <div class="caps-band__size">80 bytes</div>
    <div class="caps-band__at">at 400</div>
  </div>
  <div class="caps-band__block caps-band__block--d" style="flex-grow: 72">
    <div class="caps-band__name">Y</div>
    <div class="caps-band__size">72 bytes</div>
    <div class="caps-band__at">at 480</div>
  </div>
  <div class="caps-band__block caps-band__block--room" style="flex-grow: 56">
    <div class="caps-band__name">room</div>
    <div class="caps-band__size">56 bytes</div>
    <div class="caps-band__at">at 552</div>
  </div>
  <div class="caps-band__block caps-band__block--e" style="flex-grow: 104">
    <div class="caps-band__name">border</div>
    <div class="caps-band__size">104 bytes</div>
    <div class="caps-band__at">at 608</div>
  </div>
</div>
<div class="caps-objs">
  <div class="caps-obj caps-obj--e">
    <div class="caps-obj__head">
      <span class="caps-obj__name">border</span>
      <span class="caps-obj__note">ends the section X, Y</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--alloc">
        <span class="caps-obj__field">alloc.prev</span>
        <span class="caps-obj__value"><span class="caps-pos caps-pos--d">480</span></span>
      </div>
      <div class="caps-obj__row fam--alloc">
        <span class="caps-obj__field">alloc.reserve</span>
        <span class="caps-obj__value">35</span>
      </div>
    </div>
  </div>
</div>
```

1. The border's `prev` is the position of the last object of its section:
   `Y`, at 480.
2. `Y` ends at 480 + 72 = 552. The border stands at 608. The room between is
   608 − 552 = 56 bytes.
3. `reserve` is 35: the room is wanted to be 35 percent of the used size of
   the section, 80 + 72 = 152 bytes, so about 53. The word is the intention.
   The 56 bytes that are there are the fact.
