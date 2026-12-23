# Tree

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
        <div class="caps-lane__fam caps-lane__fam--bag caps-lane__fam--focus caps-lane__fam--span2">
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

The tree words are bits 2 to 6 of caps byte 3:

```
bit 0   tree.bag.head      word: the id of the first child
bit 1   tree.bag.count     word: how many children
bit 2   tree.item.prev     word: the id of the previous sibling
bit 3   tree.item.next     word: the id of the next sibling
bit 4   tree.link.parent   word: the id of the bag
```

Bits 0–1 are the {doc}`../caps/acl` words. Bit 7 is free.
{doc}`../caps/magic` lives on caps 6.
Neither is part of the tree.

Nesting is the tree's only membership law: a team's members ride its
bag like a module's doors ({doc}`credit`), and no list of ids outside
the tree words holds a child. The bag NAMES; the tree ADOPTS by
`tree.link.parent` (round C2 — credit.md's membership law): a bag
entry whose link.parent is not the bag holder is a reference the
tree never renders as a child.

The tree is the third way to address an object: where it hangs, and what
hangs under it. One group, three ends: {doc}`bag`, {doc}`item`, {doc}`link` under
`tree`. Bag is the parent end (`tree.bag.head` / `count`). Item is
the sibling ring (`tree.item.prev` / `next`). Link is the way up
(`tree.link.parent`, at least on the head of a ring).
Nothing in the band stores a tree as such. The tree is what these ids add
up to.

```{raw} html
<div class="caps-tree">
```

```{raw} html
:file: _tree.html
```

```{raw} html
</div>
```

Each row of cards is one item ring, closed by the dashed tag. The purple lines are
the bags' `head`, the way down into an item ring. Every card names its parent in
a badge, the way up.

## The words in the bytes

What an object has of the tree depends on its role, and caps byte 3 says it.
The root has no parent and no siblings, so it has only the bag bits. A bag
inside the tree has both. A leaf holds nothing, so it has only the item and link bits.

| role | in the tree above | caps 3 | words |
|---|---|---|---|
| root | `0` | `03` | <span class="caps-tag fam--bag">tree.bag.head</span> <span class="caps-tag fam--bag">tree.bag.count</span> |
| bag | `7`, `8` | `1F` | <span class="caps-tag fam--bag">tree.bag.*</span> <span class="caps-tag fam--item">tree.item.*</span> <span class="caps-tag fam--link">tree.link.parent</span> |
| leaf | `9`, `12`, `20`, `21` | `1C` | <span class="caps-tag fam--item">tree.item.*</span> <span class="caps-tag fam--link">tree.link.parent</span> |

The bag `8` from the tree, as bytes. Gate `11` has bit 0 and bit 4, which
names caps byte 3. Caps 3 `1F` has bits 0 to 4. The five words follow the
prefix in bit order, bag first, then item, then link, so the place of each is
fixed by which bits are set:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__group caps-bytes__group--object" data-label="prefix: 8 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--gate">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>11</b><i>0001 0001</i></span>
      </div>
      <div class="caps-bytes__cap">gate</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--c3">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>1F</b><i>0001 1111</i></span>
      </div>
      <div class="caps-bytes__cap">caps 3</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b><i>×6</i></span>
      </div>
      <div class="caps-bytes__cap">pad to 8</div>
    </div>
  </div>
  <div class="caps-bytes__group" data-label="words: 40 bytes">
    <div class="caps-bytes__seg fam--bag">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--e">20</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">head, at 8</div>
    </div>
    <div class="caps-bytes__seg fam--bag">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b>2</b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">count, at 16</div>
    </div>
    <div class="caps-bytes__seg fam--item">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--d">12</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">prev, at 24</div>
    </div>
    <div class="caps-bytes__seg fam--item">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--c">9</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">next, at 32</div>
    </div>
    <div class="caps-bytes__seg fam--link">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--a">7</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">parent, at 40</div>
    </div>
  </div>
</div>
```

The object is 48 bytes. The leaf `21` has only the item and link bits, caps 3
`1C`: the same three words, and no head and count in front of them.

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__group caps-bytes__group--object" data-label="prefix: 8 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--gate">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>11</b><i>0001 0001</i></span>
      </div>
      <div class="caps-bytes__cap">gate</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--c3">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>1C</b><i>0001 1100</i></span>
      </div>
      <div class="caps-bytes__cap">caps 3</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b><i>×6</i></span>
      </div>
      <div class="caps-bytes__cap">pad to 8</div>
    </div>
  </div>
  <div class="caps-bytes__group" data-label="words: 24 bytes">
    <div class="caps-bytes__seg fam--item">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--e">20</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">prev, at 8</div>
    </div>
    <div class="caps-bytes__seg fam--item">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--e">20</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">next, at 16</div>
    </div>
    <div class="caps-bytes__seg fam--link">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--b">8</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">parent, at 24</div>
    </div>
  </div>
</div>
```

And the root, with only the bag bits, caps 3 `03`:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__group caps-bytes__group--object" data-label="prefix: 8 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--gate">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>11</b><i>0001 0001</i></span>
      </div>
      <div class="caps-bytes__cap">gate</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--c3">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>03</b><i>0000 0011</i></span>
      </div>
      <div class="caps-bytes__cap">caps 3</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b><i>×6</i></span>
      </div>
      <div class="caps-bytes__cap">pad to 8</div>
    </div>
  </div>
  <div class="caps-bytes__group" data-label="words: 16 bytes">
    <div class="caps-bytes__seg fam--bag">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--a">7</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">head, at 8</div>
    </div>
    <div class="caps-bytes__seg fam--bag">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b>1</b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">count, at 16</div>
    </div>
  </div>
</div>
```

These objects carry nothing but the tree words, to keep the bytes readable. A
real object has more caps bytes next to caps 3: an id, a type, and for a
bag the version word.

## Three moves

Everything in the tree is reached with three moves, and each reads one word:

- **up** by `tree.link.parent` (bit 4): to the bag the object hangs under
- **sideways** by `tree.item.next` (bit 3): to the next sibling, round the item ring
- **down** by `tree.bag.head` (bit 0): to the first child of a bag

The {doc}`bag` page walks the whole tree with them. A walk needs no list of
all objects and no depth counter.

`tree.link.parent` is its own bit, so both shapes are allowed: a ring
puts the parent word only on the head child and saves the words on the
others (up from a non-head child walks `tree.item.prev` to the head
first), or a ring writes the parent on every child for one-step ups.
Which shape a tree uses is a contract of its type Impl — the band
carries both without a rule of its own. See {doc}`link`.

## Finding a child by name

A path is names joined by dots, and a name stands in the object
({doc}`identity`). To resolve `top.a.a2` in the tree above, a reader goes down
by `head` and then sideways by `next`, comparing names, one level per name of
the path:

```{raw} html
<table class="caps-steps">
  <thead>
    <tr><th>step</th><th>looks at</th><th>its name</th><th>then</th></tr>
  </thead>
  <tbody>
    <tr>
      <td>1</td>
      <td><span class="caps-id caps-id--a">7</span> the head of the root</td>
      <td><code>top</code>, the first name of the path</td>
      <td>match: go on inside 7</td>
    </tr>
    <tr>
      <td>2</td>
      <td><span class="caps-id caps-id--b">8</span> the head of 7</td>
      <td><code>a</code>, the second name</td>
      <td>match: go on inside 8</td>
    </tr>
    <tr>
      <td>3</td>
      <td><span class="caps-id caps-id--e">20</span> the head of 8</td>
      <td><code>a1</code>, not <code>a2</code></td>
      <td>no match: <code>tree.item.next</code> is <span class="caps-id caps-id--f">21</span></td>
    </tr>
    <tr>
      <td>4</td>
      <td><span class="caps-id caps-id--f">21</span></td>
      <td><code>a2</code>, the last name</td>
      <td>match: the path ends, the object is 21</td>
    </tr>
  </tbody>
</table>
```

The result is an id. To get at the bytes, the id is resolved to an offset
({doc}`index`).

```{toctree}
:hidden:

bag
item
link
```
