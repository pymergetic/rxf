# Reserve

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
        <div class="caps-lane__group-name">header[object]</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--type caps-lane__fam--span2">
          <div class="caps-lane__fam-name">type</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">face</div>
            <div class="caps-lane__field">impl</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--reserve caps-lane__fam--focus caps-lane__fam--span2">
          <div class="caps-lane__fam-name">reserve</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">short</div>
            <div class="caps-lane__field">long</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--body caps-lane__group--span4">
        <div class="caps-lane__group-name">body[object]</div>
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

Bits 2–3 of caps byte 1 — `reserve`, the other end of `header[object]`
(with {doc}`type`). Same short/long length rule as {doc}`payload`. They sit
between type and `body[object]`:

```
short  long
  0      0     no header reserve
  1      0     short: a 1-byte length in the prefix, then that many spare bytes
  0      1     long: an 8-byte length in the prefix, then that many spare bytes
  1      1     undefined (refused)
```

`reserve` is spare room in the **prefix**, not a list of words and not
payload. The length is a count of bytes. Those bytes stand at the end of the
prefix, after every small field and before the pad to words (or before the
payload when there are no words). A reader that only needs the words skips
them.

There is no unlabeled context any more. Kind-specific data that once lived in
context is not carried here; the type system will name its own fields later.
Header reserve is only slack in the header.

## What it is for

The spare bytes keep the rest of the object still when a small field grows
into them: the length of the reserve shrinks by the same amount, the total
prefix size stays the same, and the words (and everything behind them) do not
move. When the reserve is empty, growing the prefix means a new object and a
move. Moves are cheap; reserve is optional slack, not a second layout.

It is not `border.reserve` on caps 6 ({doc}`groups`). That word is a section
policy. This family is prefix slack on caps 1.

## Against the other byte runs

| | words | reserve | payload |
|---|---|---|---|
| what it holds | one field of 8 bytes for each set bit | spare prefix bytes, no meaning | bytes of any shape |
| switched by | one caps bit for each word | `reserve.short` or `reserve.long` | `body.payload.short` or `body.payload.long` |
| the number | one for each set bit | `length`, 1 or 8 bytes in the prefix | `length`, 1 or 8 bytes in the prefix |
| where it stands | behind the padded prefix | end of the prefix, before the pad to words | behind the words (and name) |
| the meaning comes from | the bit: the format names the field | none: slack only | the type |

## A short reserve

An object with type.face and eight spare prefix bytes:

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
      <span class="caps-bytes__cell"><b>05</b><i>0000 0101</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1: type.face + reserve.short</div>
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
  <div class="caps-bytes__seg fam--reserve">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>08</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">reserve length</div>
  </div>
  <div class="caps-bytes__seg fam--reserve">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--wide"><b>··</b><i>8 spare</i></span>
    </div>
    <div class="caps-bytes__cap">reserve bytes</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×5</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 24</div>
  </div>
</div>
```

1. Gate `05`: caps byte 1 exists.
2. Caps 1 `05` is bit 0 and bit 2: `type.face` and `reserve.short`.
3. The next 8 bytes are the Face id, 5. `08` is the reserve length: eight
   spare bytes follow in the prefix.
4. The prefix is gate, caps 1, face id, length and eight spare bytes
   (19 bytes), padded to 24. There are no words and no payload in this sample.

With both reserve bits clear there is no length and no spare byte. With
`reserve.long` the length takes 8 bytes, little endian, then that many spare
bytes in the prefix.
