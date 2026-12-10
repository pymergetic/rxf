# Ring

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
      <div class="caps-lane__fam caps-lane__fam--ring caps-lane__fam--focus caps-lane__fam--span3">
        <div class="caps-lane__fam-name">ring</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">parent</div>
          <div class="caps-lane__field">prev</div>
          <div class="caps-lane__field">next</div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__fam caps-lane__fam--hold caps-lane__fam--span2">
        <div class="caps-lane__fam-name">hold</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">head</div>
          <div class="caps-lane__field">count</div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
</div>
```

Bits 0–2 of caps byte 4, the child's side of the tree:

```
bit 0   parent    word: the id of the holder
bit 1   prev      word: the id of the previous sibling
bit 2   next      word: the id of the next sibling
```

Bit 3 is free (must be 0). {doc}`hold` sits on bits 4–5.

The children of a holder form a circle. Every link is an id
({doc}`identity`), never a position, so objects can move in the band without
touching the ring.

## A ring of three

The holder `7` has the children `8`, `9` and `12`. The ids need not be
consecutive, and they say nothing about where the objects stand. A badge has
the colour of the object it names.

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">7</span>
      <span class="caps-obj__name">holder</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--hold caps-obj__row--dim">
        <span class="caps-obj__field">hold.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--hold caps-obj__row--dim">
        <span class="caps-obj__field">hold.count</span>
        <span class="caps-obj__value">3</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">8</span>
      <span class="caps-obj__name">first child</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">12</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">9</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">9</span>
      <span class="caps-obj__name">child</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">12</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--d">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--d">12</span>
      <span class="caps-obj__name">last child</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">9</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
    </div>
  </div>
</div>
```

1. `parent` is 7 in all three: every child names its holder.
2. Forwards from the first child: 8's `next` is 9, 9's `next` is 12, 12's
   `next` is 8. It is back where it started, so the walk stops. One round,
   no array, no end marker.
3. Backwards: 8's `prev` is 12, the last child. The first child's `prev` and
   the last child's `next` are what close the circle.

## A ring of one

A single child points at itself, so the circle is closed from the first
moment:

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">8</span>
      <span class="caps-obj__name">only child</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
    </div>
  </div>
</div>
```

## Taking a child out

Child `9` leaves the ring above. Its neighbours close over the gap, and its
own three ring words become 0, so it stands alone. The words that changed
have a yellow edge:

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">7</span>
      <span class="caps-obj__name">holder</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--hold caps-obj__row--dim">
        <span class="caps-obj__field">hold.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--hold caps-obj__row--changed">
        <span class="caps-obj__field">hold.count</span>
        <span class="caps-obj__value">2</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">8</span>
      <span class="caps-obj__name">first child</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">12</span></span>
      </div>
      <div class="caps-obj__row fam--ring caps-obj__row--changed">
        <span class="caps-obj__field">ring.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">12</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">9</span>
      <span class="caps-obj__name">taken out</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--ring caps-obj__row--changed">
        <span class="caps-obj__field">ring.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--ring caps-obj__row--changed">
        <span class="caps-obj__field">ring.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--ring caps-obj__row--changed">
        <span class="caps-obj__field">ring.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--d">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--d">12</span>
      <span class="caps-obj__name">last child</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      <div class="caps-obj__row fam--ring caps-obj__row--changed">
        <span class="caps-obj__field">ring.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
    </div>
  </div>
</div>
```

Two neighbours and the child change their ring words, and the holder's
`count` follows ({doc}`hold`). Nothing else in the band is touched: `8` and
`12` are found by their ids, wherever they stand.
