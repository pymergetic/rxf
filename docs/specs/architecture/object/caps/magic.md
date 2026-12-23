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
    <div class="caps-lane__label caps-lane__label--c6">caps 6</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--band caps-lane__group--focus caps-lane__group--span8">
        <div class="caps-lane__group-name">band</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--border caps-lane__fam--span2">
          <div class="caps-lane__fam-name">border</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">weight</div>
            <div class="caps-lane__field">reserve</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--world caps-lane__fam--span5">
          <div class="caps-lane__fam-name">world</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">offset</div>
            <div class="caps-lane__field">size</div>
            <div class="caps-lane__field">mint</div>
            <div class="caps-lane__field">density</div>
            <div class="caps-lane__field">end</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--magic caps-lane__fam--focus caps-lane__fam--span1">
          <div class="caps-lane__fam-name">magic</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">value</div>
          </div>
        </div>
        </div>
      </div>
    </div>
  </div>
</div>
```

Bit 7 of caps byte 6 (first extension), the third family of `band`
(beside `border` and `world`). Its own family: usual on the root,
reusable on other objects later.

```
bit 7   band.magic.value    word: the stamp
```

`magic` is a stamp. The root carries it, and opening a band checks it: a band
whose root does not show the stamp is not a valid band. The stamp is the word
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
    <div class="caps-bytes__cap">band.magic.value of the root, 8 bytes</div>
  </div>
</div>
```

`open` reads the root, loads this word and compares. Equal: the band is an
band. Different: it is refused.

## Where the word lands

An object with type.face and the stamp (caps 6 via the first extension):

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>85</b><i>1000 0101</i></span>
    </div>
    <div class="caps-bytes__cap">gate</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c1">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>01</b><i>0000 0001</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--ext">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>04</b><i>0000 0100</i></span>
    </div>
    <div class="caps-bytes__cap">ext 1</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c6">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>80</b><i>1000 0000</i></span>
    </div>
    <div class="caps-bytes__cap">caps 6</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>05</b><i>low</i></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
    </div>
    <div class="caps-bytes__cap">type.face: id 5</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×2</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 8</div>
  </div>
  <div class="caps-bytes__seg fam--magic">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>magic</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 8</div>
  </div>
</div>
```

1. Gate `85`: bit 2 and bit 7 name caps 1 and an extension.
2. Ext 1 `04` is bit 2: caps 6 exists.
3. Caps 6 `80` is bit 7: `band.magic.value`.
4. The prefix is 5 bytes (gate, caps 1, ext, caps 6, type), padded to 8, so
   the stamp sits at 8. The object is 16 bytes.
