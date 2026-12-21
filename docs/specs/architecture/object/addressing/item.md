# Item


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
      <div class="caps-lane__group caps-lane__group--access caps-lane__group--span2">
        <div class="caps-lane__group-name">access</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--acl caps-lane__fam--span2">
          <div class="caps-lane__fam-name">acl</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">allow</div>
            <div class="caps-lane__field">deny</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--tree caps-lane__group--focus caps-lane__group--span5">
        <div class="caps-lane__group-name">tree</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--bag caps-lane__fam--span2">
          <div class="caps-lane__fam-name">bag</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">head</div>
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--item caps-lane__fam--focus caps-lane__fam--span2">
          <div class="caps-lane__fam-name">item</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">prev</div>
            <div class="caps-lane__field">next</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--link caps-lane__fam--focus caps-lane__fam--span1">
          <div class="caps-lane__fam-name">link</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">parent</div>
          </div>
        </div>
      </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
</div>
```

Bits 2–3 of caps byte 3 — `tree.item`, the sibling ring under `tree`:

```
bit 2   tree.item.prev    word: the id of the previous sibling
bit 3   tree.item.next    word: the id of the next sibling
```

{doc}`bag` sits in front on bits 2–3, and {doc}`../caps/acl` on bits 0–1.
{doc}`link` follows on bit 6 (`tree.link.parent`), last of the tree words.
Bit 7 is free. {doc}`../caps/magic` lives on caps 6.

The children of a bag form a circle on `prev` / `next`. Every link is an id
({doc}`identity`), never an offset. Bag, item and link are the three ends of
`tree`, the third way an object is addressed ({doc}`tree`).

## An item ring of three

The bag `7` has the children `8`, `9` and `12`. The ids need not be
consecutive, and they say nothing about where the objects stand. A badge has
the colour of the object it names.

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">7</span>
      <span class="caps-obj__name">bag</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--bag caps-obj__row--dim">
        <span class="caps-obj__field">tree.bag.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--bag caps-obj__row--dim">
        <span class="caps-obj__field">tree.bag.count</span>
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
      <div class="caps-obj__row fam--item">
        <span class="caps-obj__field">tree.item.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">12</span></span>
      </div>
      <div class="caps-obj__row fam--item">
        <span class="caps-obj__field">tree.item.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">9</span></span>
      </div>
    <div class="caps-obj__row fam--link">
        <span class="caps-obj__field">tree.link.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      </div>
  </div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">9</span>
      <span class="caps-obj__name">child</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--item">
        <span class="caps-obj__field">tree.item.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--item">
        <span class="caps-obj__field">tree.item.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">12</span></span>
      </div>
    <div class="caps-obj__row fam--link">
        <span class="caps-obj__field">tree.link.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      </div>
  </div>
  <div class="caps-obj caps-obj--d">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--d">12</span>
      <span class="caps-obj__name">last child</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--item">
        <span class="caps-obj__field">tree.item.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">9</span></span>
      </div>
      <div class="caps-obj__row fam--item">
        <span class="caps-obj__field">tree.item.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
    <div class="caps-obj__row fam--link">
        <span class="caps-obj__field">tree.link.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      </div>
  </div>
</div>
```

1. `parent` is 7 in all three: every child names its bag.
2. Forwards from the first child: 8's `next` is 9, 9's `next` is 12, 12's
   `next` is 8. It is back where it started, so the walk stops. One round,
   no array, no end marker.
3. Backwards: 8's `prev` is 12, the last child. The first child's `prev` and
   the last child's `next` are what close the circle.

## An item ring of one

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
      <div class="caps-obj__row fam--item">
        <span class="caps-obj__field">tree.item.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--item">
        <span class="caps-obj__field">tree.item.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
    <div class="caps-obj__row fam--link">
        <span class="caps-obj__field">tree.link.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      </div>
  </div>
</div>
```

## From rings to a tree

`tree.link.parent` is its own bit, and both shapes are allowed: a ring
carries the parent word on the head child alone (up from a non-head
child walks this ring to the head first), or on every child for a
one-step up. Which shape a tree uses is a contract of its type Impl;
the ring itself does not care. See {doc}`link`.

Nothing in the band stores a tree. Two rules make one: every object names one
parent in `tree.link.parent`, and the objects that name the same parent form one
ring.

Take the item ring of three from above and let `8` be a bag too: its children
`20` and `21` form an item ring of their own and name `8` as their parent. The
bag `7` hangs under the root, `0`.

```{raw} html
<div class="caps-tree caps-tree--item">
```

```{raw} html
:file: _tree.html
```

```{raw} html
</div>
```

Every row of cards is one item ring. The amber arrow is a `next` link from one
child to the next, and the dashed tag is the last child's `next`, which leads
back to the first: the item ring is closed. The purple lines are the bags'
`head` ({doc}`bag`); they are only the way down from a bag into its ring.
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
  they carry no bag words.

## Taking a child out

Child `9` leaves the item ring above. Its neighbours close over the gap, and its
own three item/link words become 0, so it stands alone. The words that changed
have a yellow edge:

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">7</span>
      <span class="caps-obj__name">bag</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--bag caps-obj__row--dim">
        <span class="caps-obj__field">tree.bag.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--bag caps-obj__row--changed">
        <span class="caps-obj__field">tree.bag.count</span>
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
      <div class="caps-obj__row fam--item">
        <span class="caps-obj__field">tree.item.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">12</span></span>
      </div>
      <div class="caps-obj__row fam--item caps-obj__row--changed">
        <span class="caps-obj__field">tree.item.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">12</span></span>
      </div>
    <div class="caps-obj__row fam--link">
        <span class="caps-obj__field">tree.link.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      </div>
  </div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">9</span>
      <span class="caps-obj__name">taken out</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--item caps-obj__row--changed">
        <span class="caps-obj__field">tree.link.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--item caps-obj__row--changed">
        <span class="caps-obj__field">tree.item.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--item caps-obj__row--changed">
        <span class="caps-obj__field">tree.item.next</span>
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
      <div class="caps-obj__row fam--item caps-obj__row--changed">
        <span class="caps-obj__field">tree.item.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--item">
        <span class="caps-obj__field">tree.item.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
    <div class="caps-obj__row fam--link">
        <span class="caps-obj__field">tree.link.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      </div>
  </div>
</div>
```

Two neighbours and the child change their item/link words, and the bag's
`count` follows ({doc}`bag`). Nothing else in the band is touched: `8` and
`12` are found by their ids, wherever they stand.
