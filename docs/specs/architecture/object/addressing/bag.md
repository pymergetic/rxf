# Bag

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
        <div class="caps-lane__fam caps-lane__fam--bag caps-lane__fam--focus caps-lane__fam--span2">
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
        <div class="caps-lane__fam caps-lane__fam--link caps-lane__fam--span1">
          <div class="caps-lane__fam-name">link</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">parent</div>
          </div>
        </div>
      </div>
      </div>
      <div class="caps-lane__group caps-lane__group--access caps-lane__group--span1">
        <div class="caps-lane__group-name">access</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--control caps-lane__fam--span1">
          <div class="caps-lane__fam-name">control</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">list</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--inherit caps-lane__group--span2">
        <div class="caps-lane__group-name">inherit</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--bases caps-lane__fam--span1">
          <div class="caps-lane__fam-name">bases</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--reverse caps-lane__fam--span1">
          <div class="caps-lane__fam-name">reverse</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        </div>
      </div>
    </div>
  </div>
</div>
```

Bits 0–1 of caps byte 3 — `tree.bag`, the parent end of `tree`:

```
bit 0   tree.bag.head     word: the id of the first child; 0 when there is none
bit 1   tree.bag.count    word: how many children the item ring holds
```

{doc}`item` (`tree.item.prev` / `next`) follows on bits 2–3, then
{doc}`link` (`tree.link.parent`) on bit 4. {doc}`../caps/acl`
(`access.control.list` — one reading is the {doc}`credit` list seat)
sits behind on bit 5. Bits 6–7 are
{doc}`../caps/inherit`.
{doc}`../caps/magic` lives on caps 6.

`tree.bag` knows where to start and how many children there are. The children
carry {doc}`item` and at least one {doc}`link` back. Together the three ends
are the {doc}`tree` group.

## Walking the children

The bag `7` with the item ring of three from {doc}`item`:

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">7</span>
      <span class="caps-obj__name">bag</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--bag">
        <span class="caps-obj__field">tree.bag.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--bag">
        <span class="caps-obj__field">tree.bag.count</span>
        <span class="caps-obj__value">3</span>
      </div>
    </div>
  </div>
</div>
<table class="caps-steps">
  <thead>
    <tr><th>step</th><th>visits</th><th>its tree.item.next</th><th>then</th></tr>
  </thead>
  <tbody>
    <tr>
      <td>1</td>
      <td><span class="caps-id caps-id--b">8</span> the head</td>
      <td><span class="caps-id caps-id--c">9</span></td>
      <td>go to 9</td>
    </tr>
    <tr>
      <td>2</td>
      <td><span class="caps-id caps-id--c">9</span></td>
      <td><span class="caps-id caps-id--d">12</span></td>
      <td>go to 12</td>
    </tr>
    <tr>
      <td>3</td>
      <td><span class="caps-id caps-id--d">12</span></td>
      <td><span class="caps-id caps-id--b">8</span></td>
      <td>that is the head again: stop. Three children seen, <code>count</code> was 3.</td>
    </tr>
  </tbody>
</table>
```

An empty bag has `head` 0 and `count` 0, and a walk does not start.

## Down the tree

A bag keeps one id of its children: the first. That is enough to reach
everything below it. The first child's `next` leads to the second, and so on
round the item ring; and a child that is a bag itself has its own `head`, one
level further down. This is the tree from {doc}`item`, now with the weight on
the purple lines:

```{raw} html
<div class="caps-tree caps-tree--bag">
```

```{raw} html
:file: _tree.html
```

```{raw} html
</div>
```

Each purple line is one `head` word, and each row of cards is the item ring it
leads into. `count` says how many children that ring has: 1 under the root, 3
under `7`, 2 under `8`. The leaves `9`, `12`, `20` and `21` hold nothing and
carry no bag words.

Walking the whole tree takes three moves and nothing else: **down** by
`head`, **sideways** by `next` until the item ring is back at its first child, and
**up** by `parent`. The walk below visits every object once:

```{raw} html
<table class="caps-steps">
  <thead>
    <tr><th>step</th><th>at</th><th>reads</th><th>then</th></tr>
  </thead>
  <tbody>
    <tr>
      <td>1</td>
      <td><span class="caps-id">0</span> root</td>
      <td><code>tree.bag.head</code> = <span class="caps-id caps-id--a">7</span></td>
      <td>down to 7</td>
    </tr>
    <tr>
      <td>2</td>
      <td><span class="caps-id caps-id--a">7</span></td>
      <td><code>tree.bag.head</code> = <span class="caps-id caps-id--b">8</span></td>
      <td>down to 8</td>
    </tr>
    <tr>
      <td>3</td>
      <td><span class="caps-id caps-id--b">8</span></td>
      <td><code>tree.bag.head</code> = <span class="caps-id caps-id--e">20</span></td>
      <td>down to 20</td>
    </tr>
    <tr>
      <td>4</td>
      <td><span class="caps-id caps-id--e">20</span></td>
      <td>no bag words, a leaf. <code>tree.item.next</code> = <span class="caps-id caps-id--f">21</span></td>
      <td>sideways to 21</td>
    </tr>
    <tr>
      <td>5</td>
      <td><span class="caps-id caps-id--f">21</span></td>
      <td>a leaf. <code>tree.item.next</code> = <span class="caps-id caps-id--e">20</span>, the head of this ring</td>
      <td>ring done, 2 children as <code>count</code> says. Up: <code>tree.link.parent</code> = <span class="caps-id caps-id--b">8</span></td>
    </tr>
    <tr>
      <td>6</td>
      <td><span class="caps-id caps-id--b">8</span></td>
      <td><code>tree.item.next</code> = <span class="caps-id caps-id--c">9</span></td>
      <td>sideways to 9</td>
    </tr>
    <tr>
      <td>7</td>
      <td><span class="caps-id caps-id--c">9</span></td>
      <td>a leaf. <code>tree.item.next</code> = <span class="caps-id caps-id--d">12</span></td>
      <td>sideways to 12</td>
    </tr>
    <tr>
      <td>8</td>
      <td><span class="caps-id caps-id--d">12</span></td>
      <td>a leaf. <code>tree.item.next</code> = <span class="caps-id caps-id--b">8</span>, the head of this ring</td>
      <td>ring done, 3 children. Up: <code>tree.link.parent</code> = <span class="caps-id caps-id--a">7</span></td>
    </tr>
    <tr>
      <td>9</td>
      <td><span class="caps-id caps-id--a">7</span></td>
      <td><code>tree.item.next</code> = <span class="caps-id caps-id--a">7</span>, the head of the root's ring</td>
      <td>ring done, 1 child. Up: <code>tree.link.parent</code> = <span class="caps-id">0</span></td>
    </tr>
    <tr>
      <td>10</td>
      <td><span class="caps-id">0</span> root</td>
      <td>the root has no item/link words</td>
      <td>back at the top: the walk is over</td>
    </tr>
  </tbody>
</table>
```

The walk needs no list of all objects and no depth counter. Where it is in
the tree is in the words it reads.

## How the head moves

`head` is always the first child of the item ring. A new child hangs last, or in
front of a named child. Hanging it in front of the first one makes it the
first, and a leaving first child hands its place to its `next`. `count` goes
up and down with every child that comes and leaves.

```{raw} html
<table class="caps-steps">
  <thead>
    <tr><th>step</th><th>what happens</th><th>ring, first to last</th><th>head</th><th>count</th></tr>
  </thead>
  <tbody>
    <tr>
      <td>0</td>
      <td>start</td>
      <td>
        <span class="caps-id caps-id--b">8</span>
        <span class="caps-id caps-id--c">9</span>
        <span class="caps-id caps-id--d">12</span>
      </td>
      <td><span class="caps-id caps-id--b">8</span></td>
      <td>3</td>
    </tr>
    <tr>
      <td>1</td>
      <td>15 hangs last</td>
      <td>
        <span class="caps-id caps-id--b">8</span>
        <span class="caps-id caps-id--c">9</span>
        <span class="caps-id caps-id--d">12</span>
        <span class="caps-id caps-id--e">15</span>
      </td>
      <td><span class="caps-id caps-id--b">8</span> same</td>
      <td>4</td>
    </tr>
    <tr>
      <td>2</td>
      <td>16 hangs in front of the first child</td>
      <td>
        <span class="caps-id">16</span>
        <span class="caps-id caps-id--b">8</span>
        <span class="caps-id caps-id--c">9</span>
        <span class="caps-id caps-id--d">12</span>
        <span class="caps-id caps-id--e">15</span>
      </td>
      <td><span class="caps-id">16</span> moved</td>
      <td>5</td>
    </tr>
    <tr>
      <td>3</td>
      <td>16, the first child, leaves</td>
      <td>
        <span class="caps-id caps-id--b">8</span>
        <span class="caps-id caps-id--c">9</span>
        <span class="caps-id caps-id--d">12</span>
        <span class="caps-id caps-id--e">15</span>
      </td>
      <td><span class="caps-id caps-id--b">8</span> its <code>next</code></td>
      <td>4</td>
    </tr>
    <tr>
      <td>4</td>
      <td>all four leave</td>
      <td>empty</td>
      <td><span class="caps-id caps-id--none">0</span></td>
      <td>0</td>
    </tr>
  </tbody>
</table>
```

`count` is a cache: the item ring is the truth. Whoever hangs or removes a child
keeps it current, and a reader that doubts it walks the item ring. The root holds
like any other object; id 0 is a valid parent.

## Lock-free readers (seqlock)

Readers of an item ring can avoid taking a lock with a seqlock counter on the
bag: the writer makes it odd before it changes the ring and even when done
(two higher than before). A reader accepts what it saw only if the counter
was even before and the same after.

That counter is **not** {doc}`../caps/version` (`version.face.current` is the
live Impl of a Face). A bag seqlock bit is not on the map yet; until it is,
writers take the ordinary lock for item-ring changes.
