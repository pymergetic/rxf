# Ring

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
    <div class="caps-lane__label caps-lane__label--c5">caps 5</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--ring caps-lane__group--focus caps-lane__group--span2">
        <div class="caps-lane__group-name">ring</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--inst caps-lane__fam--focus caps-lane__fam--span2">
          <div class="caps-lane__fam-name">inst</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">prev</div>
            <div class="caps-lane__field">next</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
</div>
```

Bits 0–1 of caps byte 5 — group `ring`, family `inst`:

```
bit 0   ring.inst.prev     word: previous instance in the ring
bit 1   ring.inst.next     word: next instance in the ring
```

The instance is the ring member. `prev` / `next` walk the instances of one
Impl, parallel to `tree.item` and `version.impl.prev` / `next`. The way
back to that Impl is `type.impl`. A **run** — the machine stack of one
intrinsic call, the exception of a stackless band ({doc}`../../code`)
— is a ring member like any instance: created in `temp`, pinned to
its Impl, freed when the run ends.

The holder end is {doc}`hold` on the Impl. A Face carries neither end.
Bits 2–7 of caps 5 hold the `layout` family
({doc}`../../language` — *the layout caps family*): `layout.width`,
`layout.field.count` on a type Impl, `layout.offset`, `layout.ref.face`,
`layout.ref.impl`, `layout.marker` on a field object.

## Where the words land

An instance with `type.face`, `type.impl` and a ring of one:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>45</b><i>0100 0101</i></span>
    </div>
    <div class="caps-bytes__cap">gate</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c1">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>03</b><i>0000 0011</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c5">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>03</b><i>0000 0011</i></span>
    </div>
    <div class="caps-bytes__cap">caps 5</div>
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
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>16</b><i>low</i></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
    </div>
    <div class="caps-bytes__cap">type.impl: id 22</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×5</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 24</div>
  </div>
  <div class="caps-bytes__seg fam--ring">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>prev</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">ring.inst.prev, at 24</div>
  </div>
  <div class="caps-bytes__seg fam--ring">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>next</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">ring.inst.next, at 32</div>
  </div>
</div>
```

1. Gate `45`: bit 2 and bit 6 name caps 1 and caps 5.
2. Caps 1 `03` is bit 0 and bit 1: `type.face` and `type.impl`. Caps 5
   `03` is bits 0–1: `ring.inst.prev` and `next`.
3. The prefix is 19 bytes (header 3, Face id 8, Impl id 8), padded to 24.
   `prev` sits at 24, `next` at 32. The object is 40 bytes.
   A ring of one closes on itself: `prev` and `next` are this instance.
