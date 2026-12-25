# Inherit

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
      <div class="caps-lane__group caps-lane__group--tree caps-lane__group--span5">
        <div class="caps-lane__group-name">tree</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--bag caps-lane__fam--span2">
          <div class="caps-lane__fam-name">bag</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">head</div>
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--item caps-lane__fam--span2">
          <div class="caps-lane__fam-name">item</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">prev</div>
            <div class="caps-lane__field">next</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--link caps-lane__fam--span1">
          <div class="caps-lane__fam-name">link</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">parent</div>
          </div>
        </div>
      </div>
      </div>
      <div class="caps-lane__group caps-lane__group--access caps-lane__group--span1">
        <div class="caps-lane__group-name">access</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--control caps-lane__fam--span1">
          <div class="caps-lane__fam-name">control</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">list</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--inherit caps-lane__group--focus caps-lane__group--span2">
        <div class="caps-lane__group-name">inherit</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--bases caps-lane__fam--focus caps-lane__fam--span1">
          <div class="caps-lane__fam-name">bases</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--reverse caps-lane__fam--focus caps-lane__fam--span1">
          <div class="caps-lane__fam-name">reverse</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        </div>
      </div>
    </div>
  </div>
</div>
```

Bits 6–7 of caps byte 3 — group `inherit`, behind {doc}`acl`:

```
bit 6   inherit.bases.count      word: N bases, then N Face+Impl pairs
bit 7   inherit.reverse.count    word: how many Impls point at this Impl
```

Two counters between Impls. `inherit.bases.count` says how many Impls
this Impl points at; it produces the pair list.
`inherit.reverse.count` says how many Impls point at this Impl; it is
a number only.

A Face carries neither counter: a Face has no base list, and only an
Impl knows what it calls — an Impl always points at an Impl. Every Impl
always carries both counters. A count of 0 is still a word: Impl
`object@V1` has `inherit.bases.count` 0, Impl `mapping@V1` has
`inherit.reverse.count` 0. Instances carry neither.

Word order is bit order: `inherit.bases.count`, then
`inherit.reverse.count`, then later words. The pair list is not caps
bits. It follows the last word, 16 bytes per pair, Face id then Impl id.
{doc}`../index` places every other word from the caps bits alone; the
pair list is the extra length that the count names.

`type.face` walks the catalog to the root. Inheritance walks the pair list
on the Impl.

## Inheritance axis

Only Impls carry the counters. A Face carries neither. Instances
do not.

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">5</span>
      <span class="caps-obj__name">module</span>
      <span class="caps-obj__note">a Face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit</span>
        <span class="caps-obj__value">none — Face</span>
      </div>
    </div>
  </div>
  <div class="caps-obj">
    <div class="caps-obj__head">
      <span class="caps-id">22</span>
      <span class="caps-obj__name">module@V3</span>
      <span class="caps-obj__note">Impl of module</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id">5</span></span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__pairs">
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 0</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--c">4</span><span class="caps-id caps-id--d">40</span></span>
        </div>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">0</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--e">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--e">23</span>
      <span class="caps-obj__name">string</span>
      <span class="caps-obj__note">a Face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit</span>
        <span class="caps-obj__value">none — Face</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">4</span>
      <span class="caps-obj__name">object</span>
      <span class="caps-obj__note">the root, a Face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit</span>
        <span class="caps-obj__value">none — Face</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">6</span>
      <span class="caps-obj__name">list</span>
      <span class="caps-obj__note">a Face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit</span>
        <span class="caps-obj__value">none — Face</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--h">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--h">9</span>
      <span class="caps-obj__name">mapping</span>
      <span class="caps-obj__note">a Face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit</span>
        <span class="caps-obj__value">none — Face</span>
      </div>
    </div>
  </div>
  <div class="caps-obj">
    <div class="caps-obj__head">
      <span class="caps-id">24</span>
      <span class="caps-obj__name">list@V1</span>
      <span class="caps-obj__note">Impl of list</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">6</span></span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__pairs">
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 0</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--c">4</span><span class="caps-id caps-id--g">41</span></span>
        </div>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">1</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--h">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--h">25</span>
      <span class="caps-obj__name">mapping@V1</span>
      <span class="caps-obj__note">Impl of mapping</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--h">9</span></span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">2</span>
      </div>
      <div class="caps-obj__pairs">
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 0</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--c">4</span><span class="caps-id caps-id--g">41</span></span>
        </div>
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 1</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--a">6</span><span class="caps-id">24</span></span>
        </div>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">0</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--d">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--d">40</span>
      <span class="caps-obj__name">object@V1</span>
      <span class="caps-obj__note">Impl, older</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">4</span></span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">4</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--g">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--g">41</span>
      <span class="caps-obj__name">object@V2</span>
      <span class="caps-obj__note">Impl, live</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">4</span></span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">2</span>
      </div>
    </div>
  </div>
</div>
```

Count `1` means one pair follows the last word. On `module@V3` that
pair is Face `4` «object» and Impl `40` «object@V1». `string@V1`
inherited the same edition; the pair sits on the string Impl. On
`list@V1` that pair is Face `4` and Impl `41` «object@V2». Count `2`
on `mapping@V1` produces two pairs: `(4, 41)` then `(6, 24)`. A later
move of `version.face.current` on «object» does not rewrite an existing
pair. Impl `40` reverse is 4: `module@V1`, `module@V2`, `module@V3`
and `string@V1` point at it. Impl `41` reverse is 2: `list@V1` and
`mapping@V1`. Impl `24` reverse is 1: `mapping@V1`. Same ids as
{doc}`../types/sample`.

## The wired axis (round IN)

Both counters are LIVE end to end. The lower door writes them: a
class head's bases clause — `class Echo(Base):` — resolves every
base at build time through the module scope (the same resolution a
field type walks; the streaming law keeps it honest: a base defined
later in the same module refuses, no backpatching of pairs), lays
`inherit.bases.count` N and its N Face+Impl pairs FIRST in the pairs
span, and increments every base's `inherit.reverse.count` in the same
transaction — a base that fails mid-walk undoes the increments already
written, so a refused lowering leaves no half inheritance. The cap is
4 bases this round (the streaming law's fixed budget).

The print door reads the pair list back and spells
`class Echo(Base1, Base2):` — the Face ids resolve through the tree,
the CamelCase law spells the names.

The release door mirrors the transaction: a releasing Impl that
carries bases decrements every base's reverse count FIRST (all
verified, all decremented, then the ring unhook — a failure
mid-walk undoes and refuses). An Impl others point at never
releases (the old law stands).

The composed door carries the same axis as records — one R_BASES
record per base (lower.rx's header names the kind) — and the
composed print spells the same head; the composed writer resolves
the base names at WRITE time, a miss refuses the writer run: the
twin honesty, the C door refuses at lower time, the composed at
write time.

## Where the pairs land

Impl «mapping@V1» (id 25) from {doc}`../types/sample`: `type.face`, both
inherit counters, `version.impl.prev` / `next` / `bind`,
`hold.inst.head` / `count`, and two bases.

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>35</b><i>0011 0101</i></span>
    </div>
    <div class="caps-bytes__cap">gate</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c1">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>01</b><i>0000 0001</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c3">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>c0</b><i>1100 0000</i></span>
    </div>
    <div class="caps-bytes__cap">caps 3</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c4">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>f8</b><i>1111 1000</i></span>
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
      <span class="caps-bytes__cell"><b>00</b><i>×4</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 16</div>
  </div>
  <div class="caps-bytes__seg fam--bases">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>2</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">bases.count, at 16</div>
  </div>
  <div class="caps-bytes__seg fam--reverse">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>0</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">reverse.count, at 24</div>
  </div>
  <div class="caps-bytes__seg fam--impl">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>25</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">prev, at 32</div>
  </div>
  <div class="caps-bytes__seg fam--impl">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>25</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">next, at 40</div>
  </div>
  <div class="caps-bytes__seg fam--impl">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>9</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">bind, at 48</div>
  </div>
  <div class="caps-bytes__seg fam--hold">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>0</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">hold head, at 56</div>
  </div>
  <div class="caps-bytes__seg fam--hold">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>0</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">hold count, at 64</div>
  </div>
  <div class="caps-bytes__seg fam--bases">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>4</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">pair 0 Face, at 72</div>
  </div>
  <div class="caps-bytes__seg fam--bases">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>41</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">pair 0 Impl, at 80</div>
  </div>
  <div class="caps-bytes__seg fam--bases">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>6</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">pair 1 Face, at 88</div>
  </div>
  <div class="caps-bytes__seg fam--bases">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>24</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">pair 1 Impl, at 96</div>
  </div>
</div>
```

1. Gate `35`: bit 2, bit 4 and bit 5 name caps 1, caps 3 and caps 4.
2. Caps 3 `c0` is bit 6 and bit 7: `inherit.bases.count` and
   `inherit.reverse.count`. Caps 4 `f8` is bits 3–7: `version.impl.prev`,
   `next`, `bind`, `hold.inst.head`, `count`.
3. The prefix is 12 bytes (header 4, Face id 8), padded to 16. Words sit
   at 16, 24, 32, 40, 48, 56, 64. Count `2` produces two pairs after the
   last word: `(4, 41)` at 72, `(6, 24)` at 88. The object is 104 bytes.
   Face `4` «object», Impl `41` «object@V2», Face `6` «list» and
   Impl `24` «list@V1» sit on the axis above.

`inherit.reverse.count` is one word and produces no pairs. It sits after
`inherit.bases.count` on an Impl. Later words follow. The pairs follow
the last word. A Face carries no inherit word: caps 3 does not exist on
a Face, so the gate names no caps 3 byte. The Face has no pair list.

Face «mapping» (id 9): `type.face`,
`version.face.head` / `count` / `current`. No inherit bits.

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>2d</b><i>0010 1101</i></span>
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
      <span class="caps-bytes__cell"><b>07</b><i>0000 0111</i></span>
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
  <div class="caps-bytes__seg fam--face">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>25</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">head, at 16</div>
  </div>
  <div class="caps-bytes__seg fam--face">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>1</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">count, at 24</div>
  </div>
  <div class="caps-bytes__seg fam--face">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>25</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">current, at 32</div>
  </div>
</div>
```

The Face object is 40 bytes. Inheritance of «mapping» is read from Impl
`25`.
