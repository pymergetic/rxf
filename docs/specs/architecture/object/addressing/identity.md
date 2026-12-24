# Identity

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
    <div class="caps-lane__label caps-lane__label--c2">caps 2</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--alloc caps-lane__group--focus caps-lane__group--span8">
        <div class="caps-lane__group-name">alloc</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--identity caps-lane__fam--focus caps-lane__fam--span4">
          <div class="caps-lane__fam-name">identity</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">me</div>
            <div class="caps-lane__field">prev</div>
            <div class="caps-lane__field">next</div>
            <div class="caps-lane__field">name_len</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--index caps-lane__fam--span4">
          <div class="caps-lane__fam-name">index</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">size</div>
            <div class="caps-lane__field">count</div>
            <div class="caps-lane__field">prev</div>
            <div class="caps-lane__field">next</div>
          </div>
        </div>
        </div>
      </div>
    </div>
  </div>
</div>
```

Bits 0–3 of caps byte 2 — `identity`, one end of `alloc` (with
{doc}`id-index`):

```
bit 0   me         word: the id of this object
bit 1   prev       word: the id before it in the circle
bit 2   next       word: the id after it in the circle
bit 3   name_len   one byte in the prefix; that many name bytes at the end
```

An id is a number, not a place. Every reference in an object is an id: the
type, an item or link word, the head of a bag, an id in a table. This page says
what an id is and how a reference is followed. The id is the second of the
three ways an object is addressed ({doc}`index`).

## Finding an id

The object with an id says so itself, in `me`. To follow a reference, a reader
walks the band from its start: it reads `me`, and if that is not the id it
wants, it steps over the object by its size and reads the next one.

Following the reference `2` in this band:

```{raw} html
<div class="caps-band">
  <div class="caps-band__block" style="flex-grow: 128">
    <div class="caps-band__name">root</div>
    <div class="caps-band__size">me 0, 128 bytes</div>
    <div class="caps-band__at">at 0</div>
  </div>
  <div class="caps-band__block caps-band__block--a" style="flex-grow: 96">
    <div class="caps-band__name">pymergetic</div>
    <div class="caps-band__size">me 1, 96 bytes</div>
    <div class="caps-band__at">at 128</div>
  </div>
  <div class="caps-band__block caps-band__block--b" style="flex-grow: 88">
    <div class="caps-band__name">rxf</div>
    <div class="caps-band__size">me 2, 88 bytes</div>
    <div class="caps-band__at">at 224</div>
  </div>
</div>
<table class="caps-steps">
  <thead>
    <tr><th>step</th><th>reads at</th><th>identity.me</th><th>is it 2?</th><th>then</th></tr>
  </thead>
  <tbody>
    <tr>
      <td>1</td>
      <td><span class="caps-offset">0</span></td>
      <td><span class="caps-id">0</span></td>
      <td><span class="caps-verdict caps-verdict--again">no</span></td>
      <td>step over 128 bytes, to <span class="caps-offset caps-offset--a">128</span></td>
    </tr>
    <tr>
      <td>2</td>
      <td><span class="caps-offset caps-offset--a">128</span></td>
      <td><span class="caps-id caps-id--a">1</span></td>
      <td><span class="caps-verdict caps-verdict--again">no</span></td>
      <td>step over 96 bytes, to <span class="caps-offset caps-offset--b">224</span></td>
    </tr>
    <tr>
      <td>3</td>
      <td><span class="caps-offset caps-offset--b">224</span></td>
      <td><span class="caps-id caps-id--b">2</span></td>
      <td><span class="caps-verdict caps-verdict--ok">yes</span></td>
      <td>found: the object stands at 224</td>
    </tr>
  </tbody>
</table>
```

An object's size comes from its own caps, so the walk needs nothing but the
band. An id that no object shows in `me` is not in the band.

The walk is the slow way. The pairs in the {doc}`id-index` objects give the
offset of an id at once, and the walk is how they are checked and made
again.

## The circle

`prev` and `next` close a circle through the objects, in the order they were
made, oldest first. The root closes it: the root's `next` is the oldest
object, its `prev` the newest, and the newest object's `next` is the root.

```{raw} html
<div class="caps-objs">
  <div class="caps-obj">
    <div class="caps-obj__head">
      <span class="caps-id">0</span>
      <span class="caps-obj__name">root</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--identity">
        <span class="caps-obj__field">me</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--identity">
        <span class="caps-obj__field">prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">2</span></span>
      </div>
      <div class="caps-obj__row fam--identity">
        <span class="caps-obj__field">next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">1</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">1</span>
      <span class="caps-obj__name">pymergetic</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--identity">
        <span class="caps-obj__field">me</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__row fam--identity">
        <span class="caps-obj__field">prev</span>
        <span class="caps-obj__value"><span class="caps-id">0</span></span>
      </div>
      <div class="caps-obj__row fam--identity">
        <span class="caps-obj__field">next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">2</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">2</span>
      <span class="caps-obj__name">rxf</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--identity">
        <span class="caps-obj__field">me</span>
        <span class="caps-obj__value">2</span>
      </div>
      <div class="caps-obj__row fam--identity">
        <span class="caps-obj__field">prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">1</span></span>
      </div>
      <div class="caps-obj__row fam--identity">
        <span class="caps-obj__field">next</span>
        <span class="caps-obj__value"><span class="caps-id">0</span></span>
      </div>
    </div>
  </div>
</div>
```

Forwards from the root: `next` is 1, then 1's `next` is 2, then 2's `next` is
0, the root again. Backwards, `prev` runs the same circle the other way:
0, 2, 1, 0. Both ways end where they began, so a walk knows when it has been
all the way round.

**Who writes the circle.** The mint-and-lay doors thread the words on every
object they lay (round CH): `index.fill` closes a placeholder batch through
the root in one root edit, `band.save` threads the alloc tables it mints,
and the lowering door (`flow.lower`) threads every family object. The root's
own `prev` is the circle's cursor — the id of the newest minted object; the
mint moves it in the same root-edit window the `world.mint` frontier moves
in, and the root's `next` names the oldest member. An object laid without
the words (a hand-built band, a pre-circle root) keeps its old shape: a
reader threads nothing, the honest downgrade — the words are the writer's
law, never the reader's refusal. When the words are there, they are the
truth: the resolver that needs no tables at all is `index.chain`
({doc}`id-index` — *The truth chain*).

## The name

The name is part of the object, not an object of its own: a length of one
byte in the prefix, and the name bytes at the end. No name costs nothing. A
name has no dot, because a path is names joined by dots. It is at most 255
bytes, since its length is one byte.

Named objects that are not doors also follow this law: the actors of
{doc}`credit` (an author Face, a team) hang in the tree by their names
and resolve by `find` the way every named object does.

An object that has only the name `rxf`:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>09</b><i>0000 1001</i></span>
    </div>
    <div class="caps-bytes__cap">gate</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c2">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>08</b><i>0000 1000</i></span>
    </div>
    <div class="caps-bytes__cap">caps 2</div>
  </div>
  <div class="caps-bytes__seg fam--identity">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>03</b><i>3 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">name_len</div>
  </div>
  <div class="caps-bytes__seg fam--identity">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>72</b><i>r</i></span>
      <span class="caps-bytes__cell"><b>78</b><i>x</i></span>
      <span class="caps-bytes__cell"><b>66</b><i>f</i></span>
    </div>
    <div class="caps-bytes__cap">name</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×2</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 8</div>
  </div>
</div>
```

Gate `09`: bit 3 is set, so caps byte 2 exists and no other. Caps 2 `08` is
bit 3, `name_len`. The length byte `03` is in the prefix, the three name bytes
stand behind it.

Shares caps byte 2 with {doc}`id-index` under `alloc`.
