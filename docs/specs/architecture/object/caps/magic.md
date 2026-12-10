# Magic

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
      <div class="caps-lane__fam caps-lane__fam--hold caps-lane__fam--span2">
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
      <div class="caps-lane__fam caps-lane__fam--magic caps-lane__fam--focus caps-lane__fam--span1">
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

Bit 5 of caps byte 4, between the {doc}`../addressing/ring` and {doc}`acl`:

```
bit 5   value    word: the stamp
```

`magic` is a stamp. The root carries it, and opening a band checks it: a band
whose root does not show the stamp is not an arena. The stamp is the word
`rxf0bj!`, little endian:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg fam--magic">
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
    <div class="caps-bytes__cap">magic.value of the root, 8 bytes</div>
  </div>
</div>
```

`open` reads the root, loads this word and compares. Equal: the band is an
arena. Different: it is refused.

## Where the word lands

An object with a short type, the stamp and the two acl words:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>25</b><i>0010 0101</i></span>
    </div>
    <div class="caps-bytes__cap">gate</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c1">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>01</b><i>0000 0001</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c4">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>E0</b><i>1110 0000</i></span>
    </div>
    <div class="caps-bytes__cap">caps 4</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>05</b><i>id 5</i></span>
    </div>
    <div class="caps-bytes__cap">type</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×4</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 8</div>
  </div>
  <div class="caps-bytes__seg fam--magic">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>magic</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 8</div>
  </div>
  <div class="caps-bytes__seg fam--acl">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>allow</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 16</div>
  </div>
  <div class="caps-bytes__seg fam--acl">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>deny</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 24</div>
  </div>
</div>
```

1. Gate `25`: bit 2 and bit 5 name caps 1 and caps 4.
2. Caps 4 `E0` is bits 5, 6 and 7: `magic.value`, `acl.allow` and `acl.deny`.
3. The prefix is 4 bytes, padded to 8, so the words start at 8. Bit order puts
   `magic` before `allow` and `deny`: the stamp at 8, `allow` at 16, `deny`
   at 24. The object is 32 bytes.
