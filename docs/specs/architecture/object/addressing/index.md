# Addressing

An object can be pointed at in three ways. Each has its own family of words,
and each answers a different question.

| | <span class="caps-tag fam--index">offset</span> | <span class="caps-tag fam--identity">id</span> | <span class="caps-tag fam--item">tree</span> |
|---|---|---|---|
| words | <span class="caps-tag fam--index">index</span> | <span class="caps-tag fam--identity">identity</span> | <span class="caps-tag fam--bag">tree.bag</span> <span class="caps-tag fam--item">tree.item</span> <span class="caps-tag fam--link">tree.link</span> |
| the question | where does the object stand in the band? | which object is it? | where does it hang, and what hangs under it? |
| the value | absolute bytes from the start of the band (not a delta) | a number | ids: the parent, the siblings, the first child |
| when the object moves | rewritten | stays the same | stays the same, it is made of ids |
| to follow it | jump to the byte | find its pair in the alloc objects | up by `parent`, down by `head`, sideways by `next` |
| used for | the order and size of the band: sections, borders, reserve, compaction | every reference between objects: the type, bag heads, item links, ids in tables | structure and names: containment, dotted paths, what a bag owns |

Offset and id share the group `alloc` on caps 2 ({doc}`id-index`,
{doc}`identity`). The tree is {doc}`tree`, made of {doc}`bag`, {doc}`item` and
{doc}`link`.

## From a path to the bytes

The three systems hand a reference on to each other. A dotted path names an
object by where it hangs. The tree turns the path into an id. The id turns
into an offset. The offset is where the bytes are.

Resolving `pymergetic.rxf` in the band of {doc}`id-index` and {doc}`identity`:

```{raw} html
<div class="caps-chain">
  <div class="caps-chain__step fam--item">
    <span class="caps-chain__cap">tree</span>
    <span class="caps-tag fam--item">pymergetic.rxf</span>
  </div>
  <span class="caps-chain__arrow">→</span>
  <div class="caps-chain__step fam--identity">
    <span class="caps-chain__cap">id</span>
    <span class="caps-id caps-id--b">2</span>
  </div>
  <span class="caps-chain__arrow">→</span>
  <div class="caps-chain__step fam--index">
    <span class="caps-chain__cap">offset</span>
    <span class="caps-offset caps-offset--b">224</span>
  </div>
</div>
<table class="caps-steps">
  <thead>
    <tr><th>step</th><th>system</th><th>what happens</th><th>result</th></tr>
  </thead>
  <tbody>
    <tr>
      <td>1</td>
      <td><span class="caps-tag fam--item">tree</span></td>
      <td>The root's <code>tree.bag.head</code> is 1, and the name of 1 is
        <code>pymergetic</code>, as the path says. The <code>tree.bag.head</code>
        of 1 is 2, and the name of 2 is <code>rxf</code>.</td>
      <td>the id <span class="caps-id caps-id--b">2</span></td>
    </tr>
    <tr>
      <td>2</td>
      <td><span class="caps-tag fam--identity">id</span></td>
      <td>Look the id up in the pairs of the alloc objects: the root holds
        the pair for 2.</td>
      <td>found at <span class="caps-offset caps-offset--b">224</span></td>
    </tr>
    <tr>
      <td>3</td>
      <td><span class="caps-tag fam--index">offset</span></td>
      <td>Read the object that stands at offset 224: its caps, its words, its
        payload.</td>
      <td>the object</td>
    </tr>
  </tbody>
</table>
```

The names in step 1 are part of the objects ({doc}`identity`), but they are
read through the tree: a path is names joined by dots, and each name is looked
up among the children of the object before it.

## Which one for what

- **Reading the band from start to end**, as a dump, a copy or a check does:
  offsets and sizes. The walk steps over each object by its size.
- **One object referring to another**: an id, always. An offset would be
  wrong after the next compaction, which rewrites offsets and leaves ids and
  item links alone.
- **Finding an object by its dotted name**: the tree for the names, then the
  id.
- **Asking what a bag holds, or who holds an object**: the tree words — the
  bag's `bag`, the child's `item` ring, and `tree.link.parent` back up.
- **Placing an object in the band, or moving it**: offsets, the borders and
  the `index` words.

```{toctree}
:hidden:

id-index
identity
tree
credit
```
