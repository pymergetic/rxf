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
      <div class="caps-lane__group caps-lane__group--version caps-lane__group--span6">
        <div class="caps-lane__group-name">version</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__group caps-lane__group--face caps-lane__group--span3">
          <div class="caps-lane__group-name">face</div>
          <div class="caps-lane__group-ends">
            <div class="caps-lane__field">head</div>
            <div class="caps-lane__field">count</div>
            <div class="caps-lane__field">current</div>
          </div>
        </div>
        <div class="caps-lane__group caps-lane__group--impl caps-lane__group--span3">
          <div class="caps-lane__group-name">impl</div>
          <div class="caps-lane__group-ends">
            <div class="caps-lane__field">prev</div>
            <div class="caps-lane__field">next</div>
            <div class="caps-lane__field">bind</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--hold caps-lane__group--focus caps-lane__group--span2">
        <div class="caps-lane__group-name">hold</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--inst caps-lane__fam--focus caps-lane__fam--span2">
          <div class="caps-lane__fam-name">inst</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">head</div>
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        </div>
      </div>
    </div>
  </div>
</div>
```

Bits 6–7 of caps byte 4 — group `hold`, behind {doc}`version`:

```
bit 6   hold.inst.head     word: id of the first instance of this Impl
bit 7   hold.inst.count    word: how many instances the ring holds
```

The Impl is the holder of the instances pinned to that edition. `hold.inst`
is the bag-like end, parallel to `tree.bag` and `version.face.head` /
`count`. Instances of a type and **runs** — the machine stack of one
intrinsic call, the exception of a stackless band ({doc}`../../code`)
— are members alike: a run pins its Impl at create and rings like
every instance. The members sit on {doc}`ring`. There is no `current` word:
instances of one Impl are equal members, not a live tip.

A Face does not carry `hold.inst.*`. An instance does not either.

## Where the words land

An Impl with `version.impl.bind` and one instance:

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
      <span class="caps-bytes__cell"><b>e0</b><i>1110 0000</i></span>
    </div>
    <div class="caps-bytes__cap">caps 4</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>04</b><i>low</i></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
    </div>
    <div class="caps-bytes__cap">type.face: id 4</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×5</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 16</div>
  </div>
  <div class="caps-bytes__seg fam--impl">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>bind</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 16</div>
  </div>
  <div class="caps-bytes__seg fam--hold">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>head</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">hold.inst.head, at 24</div>
  </div>
  <div class="caps-bytes__seg fam--hold">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>1</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">hold.inst.count, at 32</div>
  </div>
</div>
```

1. Gate `25`: bit 2 and bit 5 name caps 1 and caps 4.
2. Caps 4 `e0` is bit 5, bit 6 and bit 7: `version.impl.bind`,
   `hold.inst.head` and `hold.inst.count`.
3. The prefix is 11 bytes (header 3, Face id 8), padded to 16. `bind`
   sits at 16, `head` at 24, `count` at 32. The object is 40 bytes.
