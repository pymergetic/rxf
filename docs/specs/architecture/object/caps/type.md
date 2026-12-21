# Type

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
      <div class="caps-lane__group caps-lane__group--header caps-lane__group--focus caps-lane__group--span4">
        <div class="caps-lane__group-name">header</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--type caps-lane__fam--focus caps-lane__fam--span2">
          <div class="caps-lane__fam-name">type</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">face</div>
            <div class="caps-lane__field">impl</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--size caps-lane__fam--span2">
          <div class="caps-lane__fam-name">size</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">short</div>
            <div class="caps-lane__field">long</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--body caps-lane__group--span4">
        <div class="caps-lane__group-name">body</div>
        <div class="caps-lane__group-ends">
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
        </div>
      </div>
    </div>
  </div>
</div>
```

Bits 0–1 of caps byte 1 — `type.face` and `type.impl`, one end of
`header` (with {doc}`size`). Each set bit adds an 8-byte id in the
prefix, little endian. Both may be set; neither means no type.

```
face  impl
  0     0     no type
  1     0     face id only — identity / isinstance; not a durable layout pin
  0     1     impl id only — edition pinned; Face via version.impl.bind
  1     1     both — Face for identity, Impl pinned (usual create)
```

A **Face** is a stable catalog **holder** (name, `version.face.head` /
`count`); it has no layout of its own. An **Impl** is one edition. New
edition = new Impl object; the Face id stays. Layout-bearing instances pin
`type.impl` at create so a later `version.face.current` move cannot
reinterpret their bytes. See {doc}`../types/index`.

Order in the prefix: face id first (if present), then impl id (if present).

## A chain of faces

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">1</span>
      <span class="caps-obj__name">pymergetic</span>
      <span class="caps-obj__note">a module</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">→</div>
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">5</span>
      <span class="caps-obj__name">module</span>
      <span class="caps-obj__note">a Face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">4</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">→</div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">4</span>
      <span class="caps-obj__name">object</span>
      <span class="caps-obj__note">the root</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type caps-obj__row--dim">
        <span class="caps-obj__field">type</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">none</span></span>
      </div>
    </div>
  </div>
</div>
```

Read it from the left:

1. `pymergetic` has `type.face` set. The face id in its prefix is `5`: the
   Face `module`.
2. That Face’s own `type.face` is `4`.
3. The object with id 4 is `object`, the root. Neither type bit is set, so
   the chain ends. `pymergetic` is a `module`.

This walk is catalog usage: `type.face` names the Face. Inheritance is a
different axis, {doc}`inherit`: `inherit.bases.count` produces Face+Impl
pairs.

A badge has the colour of the object it names: every `4` above is the colour
of the card with id 4.

## Inheritance axis

A Face carries neither counter. An Impl always carries both. Instances
do not. `inherit.bases.count` is N, then a pair list of N entries. Each
entry is one base: Face id and Impl id — an Impl always points at an
Impl. `inherit.reverse.count` is how many Impls point at this Impl, a
number only. A count of 0 is still a word.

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
      <span class="caps-id">22</span>
      <span class="caps-obj__name">module@V3</span>
      <span class="caps-obj__note">Impl of module</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span></span>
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
pair is Face `4` «object» and Impl `40` «object@V1». On `list@V1`
that pair is Face `4` and Impl `41` «object@V2». Count `2` on
`mapping@V1` produces two pairs: `(4, 41)` then `(6, 24)`. Impl
`object@V1` has `inherit.bases.count` 0, so that pair list is empty.
Impl `40` reverse is 4: `module@V1`, `module@V2`, `module@V3` and
`string@V1` point at it. Impl `41` reverse is 2: `list@V1` and
`mapping@V1`. Same ids as {doc}`../types/sample`.

## Face only

An object that names Face id 5, no Impl pin:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>05</b><i>0000 0101</i></span>
    </div>
    <div class="caps-bytes__cap">gate</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c1">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>01</b><i>0000 0001</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1: type.face</div>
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
      <span class="caps-bytes__cell"><b>00</b><i>×6</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 16</div>
  </div>
</div>
```

Create usually writes `type.face` and `type.impl` (Impl often copied from
`version.face.current` at that moment). Face-only is not a durable layout pin.

## Face and Impl

Both bits set: Face id 5 and Impl id 300 in the prefix.

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>05</b><i>0000 0101</i></span>
    </div>
    <div class="caps-bytes__cap">gate</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c1">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>03</b><i>0000 0011</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1: type.face + type.impl</div>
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
      <span class="caps-bytes__cell"><b>2C</b><i>low</i></span>
      <span class="caps-bytes__cell"><b>01</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
    </div>
    <div class="caps-bytes__cap">type.impl: id 300 = 0x012C</div>
  </div>
</div>
```

`isinstance` uses the Face; layout uses the Impl. An Impl-only object skips
the Face word and reaches the Face through the Impl’s back link.
