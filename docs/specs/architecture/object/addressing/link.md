# Link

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
        <div class="caps-lane__fam caps-lane__fam--item caps-lane__fam--span2">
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

Bit 6 of caps byte 3 — `tree.link`, last end of `tree`:

```
bit 6   tree.link.parent    word: the id of the bag this object hangs under
```

{doc}`bag` and {doc}`item` sit in front of it. Bit 7 is free.

`tree.link` is the way up on the same edge whose parent end is `tree.bag`.
Without at least one `tree.link.parent` on a ring (on every child, or at least
on the head), there is no way back from a child to its bag. Membership
downward is `tree.bag.head` / `count`; upward is `tree.link.parent`.

## With the item ring

A child that carries the full child side has `tree.item.prev`, `tree.item.next` and
`tree.link.parent`. In bit order the sibling words come first and `parent` last.
The three children of bag `7` in {doc}`item` each name `7` in
`tree.link.parent`.

## Head-only parent

`parent` is its own bit, so a ring may put `tree.link.parent` only on the head
child and leave it clear on the others. Up from a non-head child then means:
walk `tree.item.prev` to the head, then read `tree.link.parent`. That saves words; it
is not a missing edge — the head still closes the relation.
