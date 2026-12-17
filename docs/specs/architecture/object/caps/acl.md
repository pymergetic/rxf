# ACL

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
      <div class="caps-lane__group caps-lane__group--access caps-lane__group--span2">
        <div class="caps-lane__group-name">access</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--acl caps-lane__fam--focus caps-lane__fam--span2">
          <div class="caps-lane__fam-name">acl</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">allow</div>
            <div class="caps-lane__field">deny</div>
          </div>
        </div>
        </div>
      </div>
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
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
</div>
```

Bits 0–1 of caps byte 3 — group `access`, family `acl`, in front of
{doc}`../addressing/bag`, {doc}`../addressing/item` and
{doc}`../addressing/link`:

```
bit 0   access.acl.allow    word: who may read or write the object
bit 1   access.acl.deny     word: who is refused, and why
```

The format fixes the two places, not what the numbers mean: a mask, an owner
id and a capability table all fit. An object that does not need access
control carries neither word.

## Where the words land

An object with type.face and the two acl words:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>15</b><i>0001 0101</i></span>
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
      <span class="caps-bytes__cell"><b>03</b><i>0000 0011</i></span>
    </div>
    <div class="caps-bytes__cap">caps 3</div>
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
      <span class="caps-bytes__cell"><b>00</b><i>×5</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 16</div>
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

1. Gate `15`: bit 2 and bit 4 name caps 1 and caps 3.
2. Caps 3 `03` is bit 0 and bit 1: `access.acl.allow` and `access.acl.deny`.
3. The prefix is 4 bytes, padded to 8, so the words start at 8: `allow` at 8,
   `deny` at 16. The object is 24 bytes.

The place of a word is the end of the padded prefix plus 8 bytes for every
set word bit before it, caps byte by caps byte ({doc}`../index`). Add
`version.current.impl`, which lives in caps 4 (after hub and rev, before
`bind`), and that bit comes after the acl bits in caps order, so both acl
words stay where they are:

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
      <span class="caps-bytes__cell"><b>03</b><i>0000 0011</i></span>
    </div>
    <div class="caps-bytes__cap">caps 3</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c4">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>10</b><i>0001 0000</i></span>
    </div>
    <div class="caps-bytes__cap">caps 4</div>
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
      <span class="caps-bytes__cell"><b>00</b><i>×3</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 8</div>
  </div>
  <div class="caps-bytes__seg fam--acl">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>allow</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 8</div>
  </div>
  <div class="caps-bytes__seg fam--acl">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>deny</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 16</div>
  </div>
  <div class="caps-bytes__seg fam--current">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>current</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 24</div>
  </div>
</div>
```

Gate `35` names caps 1, caps 3 and caps 4. Caps 3 `03` is bit 0 and bit 1,
`access.acl.allow` and `access.acl.deny`. Caps 4 `10` is bit 4, `version.current.impl`. The
object is 32 bytes.
