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

Bit 4 of caps byte 3 — `tree.link`, last end of `tree`:

```
bit 4   tree.link.parent    word: the id of the bag this object hangs under
```

{doc}`bag` and {doc}`item` sit in front of it. {doc}`../caps/acl`
(`access.control.list`) sits behind on bit 5. Bits 6–7 are
{doc}`../caps/inherit`.

## Parent at the head or on every child

Both variants are allowed; nothing in the format forces one. A ring
puts `tree.link.parent` only on the head child and leaves it clear on
the others — up from a non-head child then means: walk
`tree.item.prev` to the head, then read `tree.link.parent`. That
saves words per child. A ring that wants one-step parents writes
`tree.link.parent` on every child. Which variant a tree uses is a
contract of its type Impl: the Impl's layout says whether the parent
word is on the head alone or on every child, and the reader follows
the Impl it pinned — the band carries both shapes without a rule of
its own. A queue is the natural head-only case; a directory that
walks up often may pay the word on every child.

`parent` is its own bit, so a ring may put `tree.link.parent` only on the head
child and leave it clear on the others. Up from a non-head child then means:
walk `tree.item.prev` to the head, then read `tree.link.parent`. That saves words; it
is not a missing edge — the head still closes the relation.
