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
    <div class="caps-lane__label caps-lane__label--c4">caps 4</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--ring caps-lane__fam--span3">
        <div class="caps-lane__fam-name">ring</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">parent</div>
          <div class="caps-lane__field">prev</div>
          <div class="caps-lane__field">next</div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__fam caps-lane__fam--hold caps-lane__fam--focus caps-lane__fam--span2">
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

Bits 4–5 of caps byte 4, the holder's side of the {doc}`ring`:

```
bit 4   head    word: the id of the first child; 0 when there is none
bit 5   count   word: how many children the ring holds
```

Bit 3 is free between {doc}`ring` and this pair; bits 6–7 are free (must be 0).

The holder knows two things about its children: where to start, and how many
there are. The children themselves know the rest ({doc}`ring`).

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
