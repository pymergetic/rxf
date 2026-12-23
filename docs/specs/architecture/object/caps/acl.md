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
      <div class="caps-lane__group caps-lane__group--access caps-lane__group--focus caps-lane__group--span1">
        <div class="caps-lane__group-name">access</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--control caps-lane__fam--focus caps-lane__fam--span1">
          <div class="caps-lane__fam-name">control</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">list</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--inherit caps-lane__group--span2">
        <div class="caps-lane__group-name">inherit</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--bases caps-lane__fam--span1">
          <div class="caps-lane__fam-name">bases</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--reverse caps-lane__fam--span1">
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

Bit 5 of caps byte 3 — group `access`, family `control`, behind
{doc}`../addressing/bag`, {doc}`../addressing/item` and
{doc}`../addressing/link`:

```
bit 5   access.control.list    word: the access-control list
```

Bits 6–7 are {doc}`inherit`: `inherit.bases.count` and
`inherit.reverse.count`.

The format fixes the place, not what the number means: a mask, an owner
id, a list object and a capability table all fit. An object that does not
need access control carries no such word.

One reading of the word is {doc}`../addressing/credit` — the list seat
a work's credits ride: attribution, who made the object, born with it
and never a permission. The other readings (a mask, an owner, a
capability table) are authorization, who may touch it. The place is
one bit; the meanings stay apart.

## Where the word lands

An object with type.face and `access.control.list`:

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
      <span class="caps-bytes__cell"><b>20</b><i>0010 0000</i></span>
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
  <div class="caps-bytes__seg fam--control">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>list</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 16</div>
  </div>
</div>
```

1. Gate `15`: bit 2 and bit 4 name caps 1 and caps 3.
2. Caps 3 `20` is bit 5: `access.control.list`.
3. The prefix is 11 bytes (header 3, Face id 8), padded to 16, so the word
   starts at 16. The object is 24 bytes.

The place of a word is the end of the padded prefix plus 8 bytes for every
set word bit before it, caps byte by caps byte ({doc}`../index`). Add
`version.face.current`, which lives in caps 4 (after `version.face.head` and
`count`, before `version.impl`), and that bit comes after the list bit in caps
order, so the list word stays first among the words of this sample:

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
      <span class="caps-bytes__cell"><b>20</b><i>0010 0000</i></span>
    </div>
    <div class="caps-bytes__cap">caps 3</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c4">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>04</b><i>0000 0100</i></span>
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
      <span class="caps-bytes__cell"><b>00</b><i>×4</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 16</div>
  </div>
  <div class="caps-bytes__seg fam--control">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>list</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 16</div>
  </div>
  <div class="caps-bytes__seg fam--face">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>current</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 24</div>
  </div>
</div>
```

Gate `35` names caps 1, caps 3 and caps 4. Caps 3 `20` is bit 5,
`access.control.list`. Caps 4 `04` is bit 2, `version.face.current`. The
prefix is 12 bytes (header 4, Face id 8), padded to 16. The list word is at
16, `current` at 24. The object is 32 bytes.
