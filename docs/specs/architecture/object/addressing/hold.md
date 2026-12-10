# Hold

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
      <div class="caps-lane__fam caps-lane__fam--hold caps-lane__fam--focus caps-lane__fam--span2">
        <div class="caps-lane__fam-name">hold</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">head</div>
          <div class="caps-lane__field">count</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--ring caps-lane__fam--span3">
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

Bits 2–3 of caps byte 3, the holder's side of the {doc}`ring`:

```
bit 2   head    word: the id of the first child; 0 when there is none
bit 3   count   word: how many children the ring holds
```

{doc}`../caps/acl` sits in front of it, on bits 0–1. The {doc}`ring` follows on
bits 4–6, and {doc}`../caps/magic` on bit 7.

The holder knows two things about its children: where to start, and how many
there are. The children themselves know the rest ({doc}`ring`). Together they
make the {doc}`tree`.

## Walking the children

The holder `7` with the ring of three from {doc}`ring`:

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">7</span>
      <span class="caps-obj__name">holder</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">8</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.count</span>
        <span class="caps-obj__value">3</span>
      </div>
    </div>
  </div>
</div>
<table class="caps-steps">
  <thead>
    <tr><th>step</th><th>visits</th><th>its ring.next</th><th>then</th></tr>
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

An empty holder has `head` 0 and `count` 0, and a walk does not start.

## Down the tree

A holder keeps one id of its children: the first. That is enough to reach
everything below it. The first child's `next` leads to the second, and so on
round the ring; and a child that is a holder itself has its own `head`, one
level further down. This is the tree from {doc}`ring`, now with the weight on
the purple lines:

```{raw} html
<div class="caps-tree caps-tree--hold">
```

```{raw} html
:file: _tree.html
```

```{raw} html
</div>
```

Each purple line is one `head` word, and each row of cards is the ring it
leads into. `count` says how many children that ring has: 1 under the root, 3
under `7`, 2 under `8`. The leaves `9`, `12`, `20` and `21` hold nothing and
carry no hold words.

Walking the whole tree takes three moves and nothing else: **down** by
`head`, **sideways** by `next` until the ring is back at its first child, and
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
      <td><code>hold.head</code> = <span class="caps-id caps-id--a">7</span></td>
      <td>down to 7</td>
    </tr>
    <tr>
      <td>2</td>
      <td><span class="caps-id caps-id--a">7</span></td>
      <td><code>hold.head</code> = <span class="caps-id caps-id--b">8</span></td>
      <td>down to 8</td>
    </tr>
    <tr>
      <td>3</td>
      <td><span class="caps-id caps-id--b">8</span></td>
      <td><code>hold.head</code> = <span class="caps-id caps-id--e">20</span></td>
      <td>down to 20</td>
    </tr>
    <tr>
      <td>4</td>
      <td><span class="caps-id caps-id--e">20</span></td>
      <td>no hold words, a leaf. <code>ring.next</code> = <span class="caps-id caps-id--f">21</span></td>
      <td>sideways to 21</td>
    </tr>
    <tr>
      <td>5</td>
      <td><span class="caps-id caps-id--f">21</span></td>
      <td>a leaf. <code>ring.next</code> = <span class="caps-id caps-id--e">20</span>, the head of this ring</td>
      <td>ring done, 2 children as <code>count</code> says. Up: <code>ring.parent</code> = <span class="caps-id caps-id--b">8</span></td>
    </tr>
    <tr>
      <td>6</td>
      <td><span class="caps-id caps-id--b">8</span></td>
      <td><code>ring.next</code> = <span class="caps-id caps-id--c">9</span></td>
      <td>sideways to 9</td>
    </tr>
    <tr>
      <td>7</td>
      <td><span class="caps-id caps-id--c">9</span></td>
      <td>a leaf. <code>ring.next</code> = <span class="caps-id caps-id--d">12</span></td>
      <td>sideways to 12</td>
    </tr>
    <tr>
      <td>8</td>
      <td><span class="caps-id caps-id--d">12</span></td>
      <td>a leaf. <code>ring.next</code> = <span class="caps-id caps-id--b">8</span>, the head of this ring</td>
      <td>ring done, 3 children. Up: <code>ring.parent</code> = <span class="caps-id caps-id--a">7</span></td>
    </tr>
    <tr>
      <td>9</td>
      <td><span class="caps-id caps-id--a">7</span></td>
      <td><code>ring.next</code> = <span class="caps-id caps-id--a">7</span>, the head of the root's ring</td>
      <td>ring done, 1 child. Up: <code>ring.parent</code> = <span class="caps-id">0</span></td>
    </tr>
    <tr>
      <td>10</td>
      <td><span class="caps-id">0</span> root</td>
      <td>the root has no ring words</td>
      <td>back at the top: the walk is over</td>
    </tr>
  </tbody>
</table>
```

The walk needs no list of all objects and no depth counter. Where it is in
the tree is in the words it reads.

## How the head moves

`head` is always the first child of the ring. A new child hangs last, or in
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

`count` is a cache: the ring is the truth. Whoever hangs or removes a child
keeps it current, and a reader that doubts it walks the ring. The root holds
like any other object; id 0 is a valid parent.
