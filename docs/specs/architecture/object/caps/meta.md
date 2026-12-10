# Meta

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
    <div class="caps-lane__label caps-lane__label--c1">caps 1</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--type caps-lane__fam--span2">
        <div class="caps-lane__fam-name">type</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">short</div>
          <div class="caps-lane__field">long</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--payload caps-lane__fam--span2">
        <div class="caps-lane__fam-name">payload</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">short</div>
          <div class="caps-lane__field">long</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--trash caps-lane__fam--span2">
        <div class="caps-lane__fam-name">trash</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">short</div>
          <div class="caps-lane__field">long</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--meta caps-lane__fam--focus caps-lane__fam--span2">
        <div class="caps-lane__fam-name">meta</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">magic</div>
          <div class="caps-lane__field">context</div>
        </div>
      </div>
    </div>
  </div>
</div>
```

Bits 6–7 of caps byte 1:

```
bit 6   magic     one word
bit 7   context   a count byte in the prefix, then that many words
```

## Magic

`magic` is a stamp. The root carries it, and opening a band checks it: a band
whose root does not show the stamp is not an arena. The stamp is the word
`rxf0bj!`, little endian:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg fam--meta">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>72</b><i>r</i></span>
      <span class="caps-bytes__cell"><b>78</b><i>x</i></span>
      <span class="caps-bytes__cell"><b>66</b><i>f</i></span>
      <span class="caps-bytes__cell"><b>30</b><i>0</i></span>
      <span class="caps-bytes__cell"><b>62</b><i>b</i></span>
      <span class="caps-bytes__cell"><b>6A</b><i>j</i></span>
      <span class="caps-bytes__cell"><b>21</b><i>!</i></span>
      <span class="caps-bytes__cell"><b>00</b></span>
    </div>
    <div class="caps-bytes__cap">meta.magic of the root, 8 bytes</div>
  </div>
</div>
```

`open` reads the root, loads this word and compares. Equal: the band is an
arena. Different: it is refused.

## Context

`context` is a list of words that belong to the object but have no bit of
their own. The count is one byte in the prefix, so a context holds at most 255
words, and the words stand behind the object's own words.

The type `module` (id 5) keeps its bases there:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg fam--meta">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>02</b><i>2 words</i></span>
    </div>
    <div class="caps-bytes__cap">context count (prefix)</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--wide"><b>…</b><i>the object's own words</i></span>
    </div>
    <div class="caps-bytes__cap">words</div>
  </div>
  <div class="caps-bytes__seg fam--meta">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>1</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">context word 0: the number of bases</div>
  </div>
  <div class="caps-bytes__seg fam--meta">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b><span class="caps-id caps-id--c">4</span></b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">context word 1: a base, the id of <code>type</code></div>
  </div>
</div>
```

How does a reader know that word 0 is a number and word 1 an id? The context
has no labels of its own. The type of the object says it: `module` has type 4,
the object `type`, and the fields of `type` are `count` (a number, word 0) and
`bases` (ids, from word 1 on, as many as word 0 says). The root keeps its
world the same way: its context words are described by the fields of its
type, most of them numbers, and one of them, `free_ids`, an id.
