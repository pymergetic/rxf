# Tree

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

## Three moves

Everything in the tree is reached with three moves, and each reads one word:

- **up** by `ring.parent`: to the holder the object hangs under
- **sideways** by `ring.next`: to the next sibling, round the ring
- **down** by `hold.head`: to the first child of a holder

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
