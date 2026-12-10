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
          <div class="caps-lane__field">count</div>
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
ordered, and how big the arena is.

```
bit 0   count     word: how many id/address pairs the object holds
bit 1   prev      word: position of the alloc object before it in the ring
bit 2   next      word: position of the alloc object after it in the ring
bit 3   reserve   word: the free room wanted in front of a border
bit 4   offset    word: the physical address of the first byte of the arena
bit 5   size      word: the size of the arena in bytes
```

Bits 6–7 are free (must be 0). `reserve` belongs to the borders. `offset` and
`size`, the `arena` words, belong to the root alone.

A **position** is a number of bytes from the start of the band. It is not an
id: an id ({doc}`identity`) stays the same when an object moves, a position
is rewritten. Position is the first of the three ways an object is addressed
({doc}`index`).

## Alloc objects

An object with `count` is an **alloc object**: a table from ids to positions.
Its payload holds `count` pairs of 16 bytes, an id and then the position of
the object that has it. `prev` and `next` close the alloc objects into a ring,
by position, as the ids are closed in the circle of {doc}`identity`. The root
is the first one: its `prev` is the last alloc object, and the `next` of the
last is the root. With the root alone, both point to the root itself.

Four objects, back to back. The tables are tiny here, so that the whole band
fits in the picture; a real first table has 512 pairs (see below). The root
holds the pairs of the first three ids and is full. The pair of the next id
stands in a second alloc object, `3`, which has room for twice as many:

```{raw} html
<div class="caps-band">
  <div class="caps-band__block" style="flex-grow: 144">
    <div class="caps-band__name">root</div>
    <div class="caps-band__size">id 0, 144 bytes</div>
    <div class="caps-band__at">at 0</div>
  </div>
  <div class="caps-band__block caps-band__block--a" style="flex-grow: 96">
    <div class="caps-band__name">pymergetic</div>
    <div class="caps-band__size">id 1, 96 bytes</div>
    <div class="caps-band__at">at 144</div>
  </div>
  <div class="caps-band__block caps-band__block--b" style="flex-grow: 88">
    <div class="caps-band__name">rxf</div>
    <div class="caps-band__size">id 2, 88 bytes</div>
    <div class="caps-band__at">at 240</div>
  </div>
  <div class="caps-band__block caps-band__block--c" style="flex-grow: 152">
    <div class="caps-band__name">alloc object</div>
    <div class="caps-band__size">id 3, 152 bytes</div>
    <div class="caps-band__at">at 328</div>
  </div>
</div>
<div class="caps-objs">
  <div class="caps-obj">
    <div class="caps-obj__head">
      <span class="caps-id">0</span>
      <span class="caps-obj__name">root</span>
      <span class="caps-obj__note">the first alloc object</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--alloc">
        <span class="caps-obj__field">alloc.count</span>
        <span class="caps-obj__value">3</span>
      </div>
      <div class="caps-obj__row fam--alloc">
        <span class="caps-obj__field">alloc.prev</span>
        <span class="caps-obj__value"><span class="caps-pos caps-pos--c">328</span></span>
      </div>
      <div class="caps-obj__row fam--alloc">
        <span class="caps-obj__field">alloc.next</span>
        <span class="caps-obj__value"><span class="caps-pos caps-pos--c">328</span></span>
      </div>
      <div class="caps-obj__row fam--arena">
        <span class="caps-obj__field">arena.offset</span>
        <span class="caps-obj__value">0x40000000</span>
      </div>
      <div class="caps-obj__row fam--arena">
        <span class="caps-obj__field">arena.size</span>
        <span class="caps-obj__value">0x10000000</span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">payload</span>
        <span class="caps-obj__value">48 bytes, room for 3 pairs</span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">pair 0</span>
        <span class="caps-obj__value"><span class="caps-id">0</span> at <span class="caps-pos">0</span></span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">pair 1</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">1</span> at <span class="caps-pos caps-pos--a">144</span></span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">pair 2</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">2</span> at <span class="caps-pos caps-pos--b">240</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">3</span>
      <span class="caps-obj__name">alloc object</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--alloc">
        <span class="caps-obj__field">alloc.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__row fam--alloc">
        <span class="caps-obj__field">alloc.prev</span>
        <span class="caps-obj__value"><span class="caps-pos">0</span></span>
      </div>
      <div class="caps-obj__row fam--alloc">
        <span class="caps-obj__field">alloc.next</span>
        <span class="caps-obj__value"><span class="caps-pos">0</span></span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">payload</span>
        <span class="caps-obj__value">96 bytes, room for 6 pairs</span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">pair 0</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">3</span> at <span class="caps-pos caps-pos--c">328</span></span>
      </div>
    </div>
  </div>
</div>
```

1. `count` is 3, and the root's payload of 48 bytes has room for exactly 3
   pairs: the root is full. A pair is the id and the position: the object
   `2` stands at 240.
2. The root is the first alloc object. Its `next` is the position 328, where
   the second one stands, and its `prev` is 328 too: the second one is also
   the last, so the ring closes on it.
3. The second one, id 3, has `count` 1: it has room for 6 pairs and uses one,
   the pair of the id that did not fit into the root. Its `prev` is 0, the position of the
   root, and its `next` is 0 as well: after the last comes the root again.
4. `arena.offset` is 0x40000000: the first byte of the arena, the byte where
   the root begins, lies at this physical address. `arena.size` is 0x10000000: the
   arena is 256 MiB. A position is counted from the first byte, so the
   object at position 144 lies at the physical address 0x40000090.
5. The sizes add up. The root is 8 bytes of prefix, 11 words of 8 bytes (three of
   identity, two of hold, one of magic, three of alloc, two of arena) and 48
   bytes of payload: 144. The alloc object `3` is 8 + 6 × 8 + 96 = 152: six
   words (three of identity, three of alloc) and the payload.

### Finding an id

To find the object `3`, a reader reads the pairs of the alloc objects, one
after another, instead of walking the whole band:

```{raw} html
<table class="caps-steps">
  <thead>
    <tr><th>step</th><th>reads at</th><th>pairs hold</th><th>is 3 there?</th><th>then</th></tr>
  </thead>
  <tbody>
    <tr>
      <td>1</td>
      <td><span class="caps-pos">0</span>, the root</td>
      <td>ids 0, 1, 2</td>
      <td><span class="caps-verdict caps-verdict--again">no</span></td>
      <td>go to <code>next</code>, <span class="caps-pos caps-pos--c">328</span></td>
    </tr>
    <tr>
      <td>2</td>
      <td><span class="caps-pos caps-pos--c">328</span></td>
      <td>id 3</td>
      <td><span class="caps-verdict caps-verdict--ok">yes</span></td>
      <td>found: the object stands at 328</td>
    </tr>
  </tbody>
</table>
```

A reader that comes back to the root has read every pair: an id that is in no
pair is not in the band.

A position is only good until something moves. Whoever holds one across a
write holds a number that may now point into another object; ids do not have
that problem. When an object moves, its pair is rewritten.

### The pairs are sorted

The pairs are sorted by id, the smallest first, over all alloc objects
together: from the root on, every id of a table is smaller than every id of
the table after it. A reader that looks for an id walks the ring from the root
and stops at the first table whose last pair is not smaller than the id. Only
there it searches, by halving: a table of 1024 pairs costs 10 steps.

Ids are made in rising order, so a fresh id is larger than every other and its
pair is added at the end of the last table. Ids are used again only after the
counter has overflowed, but it must be possible, and then an id lands in the
middle. Its pair is inserted at its place: the pairs behind it in that table
move up by one place. When the table is full, its last pair moves to the front
of the next table, and so on, until a table has room; when even the last table
is full, a new alloc object is made for the pair that is left over.

When an object is released, its pair is removed and the pairs behind it in the
table move down by one place. The next table does not fill the gap: a table may
have room, and a later insert uses it.

### How the tables grow

An alloc object never grows. Its room is its payload, `payload length / 16`
pairs, and `count` says how many of them are in use. When the last table is
full, a new alloc object is made behind it, as the last of the ring, and its
own pair is the first in it. The first table has 512 pairs and every one
after it has twice as many, up to 2^20 pairs, 16 MiB; from there on every new
table is as large as the last.

| table | pairs | payload | ids in all tables so far |
|---|---|---|---|
| 1, the root | 512 | 8 KiB | 512 |
| 2 | 1024 | 16 KiB | 1536 |
| 3 | 2048 | 32 KiB | 3584 |
| … | doubles | doubles | |
| 11 | 524288 | 8 MiB | 1048064 |
| 12 | 1048576 | 16 MiB | 2096640 |
| 13 and on | 1048576 | 16 MiB | +1048576 each |

The doubling keeps the ring short: a reader has to look at twelve tables at
most for two million ids.

### Where an alloc object stands

An alloc object is an object like the others: it stands in one section, and
the rule of the sections holds for it. It is made in a section whose weight
fits its parent, never in a heavier one. There is no section of its own for
the alloc objects.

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
        <span class="caps-obj__field">alloc.reserve</span>
        <span class="caps-obj__value">35</span>
      </div>
    </div>
  </div>
</div>
```

1. The last object of the section is `Y`, at 480.
2. `Y` ends at 480 + 72 = 552. The border stands at 608. The room between is
   608 − 552 = 56 bytes.
3. `reserve` is 35: the room is wanted to be 35 percent of the used size of
   the section, 80 + 72 = 152 bytes, so about 53. The word is the intention.
   The 56 bytes that are there are the fact.
