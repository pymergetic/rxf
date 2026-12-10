# Payload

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
      <div class="caps-lane__fam caps-lane__fam--payload caps-lane__fam--focus caps-lane__fam--span2">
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

Bits 2–3 of caps byte 1: two fields, same rule as {doc}`type`.

```
short  long
  0      0     no payload
  1      0     short: a 1-byte length in the prefix, then that many payload bytes at the end
  0      1     long: an 8-byte length in the prefix, then that many payload bytes at the end
  1      1     undefined (refused)
```

The length is a count, not a reference: the bytes it counts are inside the
same object.

## A string

The string `rxf`, with a short type and a short payload:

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
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>17</b><i>id 23</i></span>
    </div>
    <div class="caps-bytes__cap">type</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>03</b><i>3 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">payload length</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>72</b><i>r</i></span>
      <span class="caps-bytes__cell"><b>78</b><i>x</i></span>
      <span class="caps-bytes__cell"><b>66</b><i>f</i></span>
    </div>
    <div class="caps-bytes__cap">payload bytes</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b></span>
    </div>
    <div class="caps-bytes__cap">pad to 8</div>
  </div>
</div>
```

1. Gate `05`: bit 2 is set, so caps byte 1 exists and no other.
2. Caps 1 `05` is bit 0 and bit 2: `type.short` and `payload.short`.
3. `17` is the type id, 23: the object `string`.
4. `03` is the payload length: three payload bytes stand at the end.
5. The object has no words, so the payload follows the prefix directly. The
   object is padded to a multiple of 8.

## Flags and numbers

The payload is plain bytes. What they mean is the type's business, the length
only says how many there are. Three values, with the same caps byte and a
different type, length and bytes. Numbers are stored little endian.

The flag `true`, of type `bool` (id 21):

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
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>15</b><i>id 21</i></span>
    </div>
    <div class="caps-bytes__cap">type: bool</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>01</b><i>1 byte</i></span>
    </div>
    <div class="caps-bytes__cap">payload length</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>01</b><i>true</i></span>
    </div>
    <div class="caps-bytes__cap">payload</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×3</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 8</div>
  </div>
</div>
```

The number `1000`, of type `u32` (id 11). It is 0x03E8, so the low byte comes
first:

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
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>0B</b><i>id 11</i></span>
    </div>
    <div class="caps-bytes__cap">type: u32</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>04</b><i>4 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">payload length</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>E8</b><i>low</i></span>
      <span class="caps-bytes__cell"><b>03</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
    </div>
    <div class="caps-bytes__cap">payload: 1000</div>
  </div>
</div>
```

The number `1`, of type `u64` (id 12), takes 8 bytes:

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
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>0C</b><i>id 12</i></span>
    </div>
    <div class="caps-bytes__cap">type: u64</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>08</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">payload length</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>01</b><i>low</i></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
    </div>
    <div class="caps-bytes__cap">payload: 1</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×4</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 16</div>
  </div>
</div>
```

Gate and caps are `05 05` in all three, and so in the string above: a short
type and a short payload. Only three things change: the type id, the length,
and the bytes. The length tells a reader how many bytes to take, whatever the
type is; the type tells what they are.

## The long form

A 1-byte length counts up to 255 bytes. A longer payload sets `payload.long`
instead, and its length takes 8 bytes, little endian. A payload of 300 bytes:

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
      <span class="caps-bytes__cell"><b>09</b><i>0000 1001</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>17</b><i>id 23</i></span>
    </div>
    <div class="caps-bytes__cap">type</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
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
    <div class="caps-bytes__cap">payload length = 300</div>
  </div>
  <div class="caps-bytes__seg fam--payload">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--wide"><b>…</b><i>300 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">payload bytes</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b></span>
    </div>
    <div class="caps-bytes__cap">pad to 312</div>
  </div>
</div>
```

Caps 1 is now `09`: bit 0 (`type.short`) and bit 3 (`payload.long`).
