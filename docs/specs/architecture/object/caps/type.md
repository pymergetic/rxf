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
      <div class="caps-lane__fam caps-lane__fam--type caps-lane__fam--focus caps-lane__fam--span2">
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
      <div class="caps-lane__fam caps-lane__fam--context caps-lane__fam--span2">
        <div class="caps-lane__fam-name">context</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">short</div>
          <div class="caps-lane__field">long</div>
        </div>
      </div>
    </div>
  </div>
</div>
```

Bits 0–1 of caps byte 1: two fields, `short` and `long`.

```
short  long
  0      0     no type
  1      0     short: the type id is 1 byte in the prefix
  0      1     long: the type id is 8 bytes in the prefix
  1      1     undefined (refused)
```

The value is the id of the object's type, little endian. It is a reference:
it names another object by its id ({doc}`../addressing/identity` shows how an id is
found).

## A chain of types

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
        <span class="caps-obj__field">type</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">→</div>
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">5</span>
      <span class="caps-obj__name">module</span>
      <span class="caps-obj__note">a type</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">4</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">→</div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">4</span>
      <span class="caps-obj__name">type</span>
      <span class="caps-obj__note">the origin</span>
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

1. `pymergetic` has `type.short` set. The type byte in its prefix is `5`: the
   id of its type.
2. The object with id 5 is `module`. It is a type, and its own type byte is
   `4`.
3. The object with id 4 is `type`, the origin of the types. Neither type bit
   is set, so it has no type and the chain ends.

A badge has the colour of the object it names: every `4` above is the colour
of the card with id 4.

## Short and long

An object that has only a type, with id 5 in the short form:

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
    <div class="caps-bytes__cap">caps 1: type.short</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>05</b><i>id 5</i></span>
    </div>
    <div class="caps-bytes__cap">type</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×5</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 8</div>
  </div>
</div>
```

The same, with id 300, needs the long form: `type.long` is set and the id
takes 8 bytes, little endian.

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
      <span class="caps-bytes__cell"><b>02</b><i>0000 0010</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1: type.long</div>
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
    <div class="caps-bytes__cap">type: id 300 = 0x012C</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×6</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 16</div>
  </div>
</div>
```

An id up to 255 fits the short form. A larger id needs the long form. The two
caps bits are the only difference between the objects.
