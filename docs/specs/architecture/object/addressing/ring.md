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
    <div class="caps-lane__label caps-lane__label--c3">caps 3</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--acl caps-lane__fam--span2">
        <div class="caps-lane__fam-name">acl</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">allow</div>
          <div class="caps-lane__field">deny</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--hold caps-lane__fam--span2">
        <div class="caps-lane__fam-name">hold</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">head</div>
          <div class="caps-lane__field">count</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--ring caps-lane__fam--focus caps-lane__fam--span3">
        <div class="caps-lane__fam-name">ring</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">parent</div>
          <div class="caps-lane__field">prev</div>
          <div class="caps-lane__field">next</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--magic caps-lane__fam--span1">
        <div class="caps-lane__fam-name">magic</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">value</div>
        </div>
      </div>
    </div>
  </div>
</div>
```

Bits 4–6 of caps byte 3, the child's side of the tree:

```
bit 4   parent    word: the id of the holder
bit 5   prev      word: the id of the previous sibling
bit 6   next      word: the id of the next sibling
```

{doc}`hold` sits in front of it, on bits 2–3, and {doc}`../caps/acl` in front of that, on bits 0–1.
{doc}`../caps/magic` sits behind it on bit 7.

The children of a holder form a circle. Every link is an id
({doc}`identity`), never a position, so objects can move in the band without
touching the ring. Ring and hold together are the third way an object is
addressed, the {doc}`tree`.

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

## From rings to a tree

Nothing in the band stores a tree. Two rules make one: every object names one
parent in `ring.parent`, and the objects that name the same parent form one
ring.

Take the ring of three from above and let `8` be a holder too: its children
`20` and `21` form a ring of their own and name `8` as their parent. The
holder `7` hangs under the root, `0`.

```{raw} html
<div class="caps-tree caps-tree--ring">
```

```{raw} html
:file: _tree.html
```

```{raw} html
</div>
```

Every row of cards is one ring. The amber arrow is a `next` link from one
child to the next, and the dashed tag is the last child's `next`, which leads
back to the first: the ring is closed. The purple lines are the holders'
`head` ({doc}`hold`); they are only the way down from a holder into its ring.
Everything else is in the cards:

- **Up.** The parent of `21` is `8`, the parent of `8` is `7`, and the parent
  of `7` is `0`. Three reads give the path from any object to the root.
- **Sideways.** Siblings are the objects that name the same parent: `8`, `9`
  and `12` name `7`, and `20` and `21` name `8`. Following `next` from `9`
  visits `12`, then `8`, then `9` again, and never leaves the children of `7`.
- **Rings do not mix.** `20` and `21` are in another circle than `8`, `9` and
  `12`. The only ways from one circle to another are `parent` (up) and `head`
  (down).
- **Leaves.** `9`, `12`, `20` and `21` are named as a parent by nobody, and
  they carry no hold words.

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
