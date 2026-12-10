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
    <div class="caps-lane__label caps-lane__label--c4">caps 4</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--hold caps-lane__fam--focus caps-lane__fam--span2">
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
      <div class="caps-lane__fam caps-lane__fam--acl caps-lane__fam--span2">
        <div class="caps-lane__fam-name">acl</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">allow</div>
          <div class="caps-lane__field">deny</div>
        </div>
      </div>
    </div>
  </div>
</div>
```

The tree words are the first five bits of caps byte 4:

```
bit 0   hold.head     word: the id of the first child
bit 1   hold.count    word: how many children
bit 2   ring.parent   word: the id of the holder
bit 3   ring.prev     word: the id of the previous sibling
bit 4   ring.next     word: the id of the next sibling
```

Bit 5 is {doc}`../caps/magic` and bits 6–7 are the {doc}`../caps/acl` words.
Neither is part of the tree.

The tree is the third way to address an object: where it hangs, and what
hangs under it. Two families of words make it, one from each side. The
{doc}`ring` is the child's side: `parent`, `prev`, `next`. The {doc}`hold` is
the holder's side: `head`, `count`. Nothing in the band stores a tree as
such. The tree is what these ids add up to.

```{raw} html
<div class="caps-tree">
```

```{raw} html
:file: _tree.html
```

```{raw} html
</div>
```

Each row of cards is one ring, closed by the dashed tag. The purple lines are
the holders' `head`, the way down into a ring. Every card names its parent in
a badge, the way up.

## The words in the bytes

What an object has of the tree depends on its role, and caps byte 4 says it.
The root has no parent and no siblings, so it has only the hold bits. A holder
inside the tree has both. A leaf holds nothing, so it has only the ring bits.

| role | in the tree above | caps 4 | words |
|---|---|---|---|
| root | `0` | `03` | <span class="caps-tag fam--hold">head</span> <span class="caps-tag fam--hold">count</span> |
| holder | `7`, `8` | `1F` | <span class="caps-tag fam--hold">head</span> <span class="caps-tag fam--hold">count</span> <span class="caps-tag fam--ring">parent</span> <span class="caps-tag fam--ring">prev</span> <span class="caps-tag fam--ring">next</span> |
| leaf | `9`, `12`, `20`, `21` | `1C` | <span class="caps-tag fam--ring">parent</span> <span class="caps-tag fam--ring">prev</span> <span class="caps-tag fam--ring">next</span> |

The holder `8` from the tree, as bytes. Gate `21` has bit 0 and bit 5, which
names caps byte 4. Caps 4 `1F` has bits 0 to 4. The five words follow the
prefix in bit order, hold first and ring behind it, so the place of each is
fixed by which bits are set:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__group caps-bytes__group--object" data-label="prefix: 8 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--gate">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>21</b><i>0010 0001</i></span>
      </div>
      <div class="caps-bytes__cap">gate</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--c4">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>1F</b><i>0001 1111</i></span>
      </div>
      <div class="caps-bytes__cap">caps 4</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b><i>×6</i></span>
      </div>
      <div class="caps-bytes__cap">pad to 8</div>
    </div>
  </div>
  <div class="caps-bytes__group" data-label="words: 40 bytes">
    <div class="caps-bytes__seg fam--hold">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--e">20</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">head, at 8</div>
    </div>
    <div class="caps-bytes__seg fam--hold">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b>2</b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">count, at 16</div>
    </div>
    <div class="caps-bytes__seg fam--ring">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--a">7</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">parent, at 24</div>
    </div>
    <div class="caps-bytes__seg fam--ring">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--d">12</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">prev, at 32</div>
    </div>
    <div class="caps-bytes__seg fam--ring">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--c">9</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">next, at 40</div>
    </div>
  </div>
</div>
```

The object is 48 bytes. The leaf `21` has only the ring bits, caps 4 `1C`: the
same three words, and no head and count in front of them.

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__group caps-bytes__group--object" data-label="prefix: 8 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--gate">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>21</b><i>0010 0001</i></span>
      </div>
      <div class="caps-bytes__cap">gate</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--c4">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>1C</b><i>0001 1100</i></span>
      </div>
      <div class="caps-bytes__cap">caps 4</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b><i>×6</i></span>
      </div>
      <div class="caps-bytes__cap">pad to 8</div>
    </div>
  </div>
  <div class="caps-bytes__group" data-label="words: 24 bytes">
    <div class="caps-bytes__seg fam--ring">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--b">8</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">parent, at 8</div>
    </div>
    <div class="caps-bytes__seg fam--ring">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--e">20</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">prev, at 16</div>
    </div>
    <div class="caps-bytes__seg fam--ring">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--e">20</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">next, at 24</div>
    </div>
  </div>
</div>
```

And the root, with only the hold bits, caps 4 `03`:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__group caps-bytes__group--object" data-label="prefix: 8 bytes">
    <div class="caps-bytes__seg caps-bytes__seg--gate">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>21</b><i>0010 0001</i></span>
      </div>
      <div class="caps-bytes__cap">gate</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--c4">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>03</b><i>0000 0011</i></span>
      </div>
      <div class="caps-bytes__cap">caps 4</div>
    </div>
    <div class="caps-bytes__seg caps-bytes__seg--pad">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell"><b>00</b><i>×6</i></span>
      </div>
      <div class="caps-bytes__cap">pad to 8</div>
    </div>
  </div>
  <div class="caps-bytes__group" data-label="words: 16 bytes">
    <div class="caps-bytes__seg fam--hold">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b><span class="caps-id caps-id--a">7</span></b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">head, at 8</div>
    </div>
    <div class="caps-bytes__seg fam--hold">
      <div class="caps-bytes__cells">
        <span class="caps-bytes__cell caps-bytes__cell--w4"><b>1</b><i>8 bytes</i></span>
      </div>
      <div class="caps-bytes__cap">count, at 16</div>
    </div>
  </div>
</div>
```

These objects carry nothing but the tree words, to keep the bytes readable. A
real object has more caps bytes next to caps 4: an id, a type, and for a
holder the version word.

## Three moves

Everything in the tree is reached with three moves, and each reads one word:

- **up** by `ring.parent` (bit 2): to the holder the object hangs under
- **sideways** by `ring.next` (bit 4): to the next sibling, round the ring
- **down** by `hold.head` (bit 0): to the first child of a holder

The {doc}`hold` page walks the whole tree with them. A walk needs no list of
all objects and no depth counter.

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
      <td>no match: <code>ring.next</code> is <span class="caps-id caps-id--f">21</span></td>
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

The result is an id. To get at the bytes, the id is resolved to a position
({doc}`index`).

```{toctree}
:hidden:

ring
hold
```
