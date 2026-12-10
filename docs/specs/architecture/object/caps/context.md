# Context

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
      <div class="caps-lane__fam caps-lane__fam--context caps-lane__fam--focus caps-lane__fam--span2">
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

Bits 6–7 of caps byte 1, a pair like {doc}`type`, {doc}`payload` and
{doc}`trash`:

```
short  long
  0      0     no context
  1      0     short: a 1-byte size in the prefix, then that many words
  0      1     long: an 8-byte size in the prefix, then that many words
  1      1     undefined (refused)
```

`context` is the object's own list of words. It holds what belongs to one
kind of object: the bases of a type, the equipment and build of a border, the
world of the root. The word bits of the caps are for fields that many kinds of
objects share, like an id or a ring link; the context is for what only this
kind needs, and one pair of bits switches the whole list.

It is the third way an object keeps data, next to its words and its payload:

| | words | context | payload |
|---|---|---|---|
| what it holds | one field of 8 bytes for each set bit, shared by many kinds of objects | a list of 8-byte words that belong to one kind of object | bytes of any shape |
| switched by | one caps bit for each word | `context.short` or `context.long`, for the whole list | `payload.short` or `payload.long`, for the whole run of bytes |
| the number | one for each set bit | `size`, 1 or 8 bytes wide in the prefix: the number of words | `length`, 1 or 8 bytes wide in the prefix: the number of bytes |
| the bytes | 8 each | 8 × `size` | `length` |
| where it stands | behind the prefix, in bit order | behind the words | behind the context |
| the meaning comes from | the bit: the format names the field | the fields of the type | the type |

With both bits clear there is no size and no word. With `context.short` set,
the object has the size in its prefix, one byte, and behind its own words as
many words of 8 bytes as the size says: 1 + 8 × size bytes in all. With
`context.long` set the size takes 8 bytes, little endian: 8 + 8 × size bytes
in all. The size is only the number of words; the bytes are 8 times it.

## What the words mean

The object does not label its context words. It keeps the values, in order,
and nothing else. The meaning comes from its type: a type has **fields**, and
a field is an object, a child of the type, that says "context word N of my
instances is a number" or "is an id". A field keeps these facts in its own
context, three words:

- `kind`: 0 for a number, 1 for the id of an object
- `position`: the index of the context word it describes
- `run`: all ones for a single word, or the index of the context word that
  says how many words, from the position on, the field describes

A border is an object of the type `border` (id 7). Its two context words are
described by two fields of `border`, `equipment` and `build`, both numbers:

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">36</span>
      <span class="caps-obj__name">original</span>
      <span class="caps-obj__note">a border</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">7</span></span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">context size</span>
        <span class="caps-obj__value">2</span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">context 0</span>
        <span class="caps-obj__value">a number</span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">context 1</span>
        <span class="caps-obj__value">a number</span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">→</div>
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">7</span>
      <span class="caps-obj__name">border</span>
      <span class="caps-obj__note">a type</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">50</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.count</span>
        <span class="caps-obj__value">2</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">50</span>
      <span class="caps-obj__name">equipment</span>
      <span class="caps-obj__note">a field</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">7</span></span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">kind</span>
        <span class="caps-obj__value">0 number</span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">position</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">run</span>
        <span class="caps-obj__value">one word</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--d">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--d">51</span>
      <span class="caps-obj__name">build</span>
      <span class="caps-obj__note">a field</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">7</span></span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">kind</span>
        <span class="caps-obj__value">0 number</span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">position</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">run</span>
        <span class="caps-obj__value">one word</span>
      </div>
    </div>
  </div>
</div>
```

1. `original` has the type `border`, so its context words are read with the
   fields of `border`: the children of object 7.
2. The field with position 0 is `equipment`: context word 0 is a number, the
   equipment. The field with position 1 is `build`: context word 1 is the
   build.
3. `original` stores only the size 2 and the two numbers. What they are and
   what kind of values they are stands in the fields of `border`, once for
   every border.

The fields keep their own facts in a context as well: `kind`, `position` and
`run` are three context words, described by the fields of the type `field`.
The root keeps its world the same way. Its context words, `limit`,
`frontier`, `mint` and the rest, are described by the fields of the type
`root`: numbers, and one id, `free_ids`.

## A list with a run

The bases of a type are a list: as many ids as there are bases. This is what
`run` is for. The type `module` (id 5) keeps its bases in its context:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg fam--context">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>02</b><i>2 words</i></span>
    </div>
    <div class="caps-bytes__cap">context size (prefix, <code>context.short</code>)</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--wide"><b>…</b><i>the object's own words</i></span>
    </div>
    <div class="caps-bytes__cap">words</div>
  </div>
  <div class="caps-bytes__seg fam--context">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>1</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">context word 0: the number of bases</div>
  </div>
  <div class="caps-bytes__seg fam--context">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b><span class="caps-id caps-id--c">4</span></b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">context word 1: a base, the id of <code>type</code></div>
  </div>
</div>
```

`module` has the type 4, the object `type`, and `type` has two fields:

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--e">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--e">52</span>
      <span class="caps-obj__name">count</span>
      <span class="caps-obj__note">a field of type</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">4</span></span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">kind</span>
        <span class="caps-obj__value">0 number</span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">position</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">run</span>
        <span class="caps-obj__value">one word</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--f">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--f">53</span>
      <span class="caps-obj__name">bases</span>
      <span class="caps-obj__note">a field of type</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.parent</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">4</span></span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">kind</span>
        <span class="caps-obj__value">1 id</span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">position</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__row fam--context">
        <span class="caps-obj__field">run</span>
        <span class="caps-obj__value">0, counted by word 0</span>
      </div>
    </div>
  </div>
</div>
```

1. `count` has position 0: context word 0 is a number. It is 1.
2. `bases` has position 1 and run 0: from word 1 on, as many words as word 0
   says, and each is an id. Word 0 is 1, so it is one word: word 1, the id 4.
3. So `module` has one base, the object `type`.

There are two numbers here: the context size in the prefix, 2, is the number
of words; `count` is a word inside the context, 1, the number of bases.

## What the arena does with them

A context word that a field says is an id is a reference like any other. The
object `type` (4) cannot be released as long as `module` holds 4 in its
context: no object is left pointing at nothing. A context word that no field
describes is only a number to the arena: whoever put an id there takes it
away first. A reader that knows the fields can call the words by name: the
equipment of `original`, not its context word 0.

## The long form

A 1-byte size reaches 255 words, which is 2040 bytes (2041 with the size). A
larger context sets `context.long` instead, and its size takes 8 bytes,
little endian. A border-like object of type 7 with a context of 300 words:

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
      <span class="caps-bytes__cell"><b>81</b><i>1000 0001</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>07</b><i>id 7</i></span>
    </div>
    <div class="caps-bytes__cap">type</div>
  </div>
  <div class="caps-bytes__seg fam--context">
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
    <div class="caps-bytes__cap">context size = 300</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×5</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 16</div>
  </div>
  <div class="caps-bytes__seg fam--context">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--wide"><b>…</b><i>300 words, 2400 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">context words</div>
  </div>
</div>
```

1. Gate `05`: caps byte 1 exists and no other.
2. Caps 1 `81` is bit 0 and bit 7: `type.short` and `context.long`.
3. `07` is the type id. The size follows it, 8 bytes: 300 words.
4. The prefix is 3 + 8 = 11 bytes, padded to 16. The 300 words follow, so the
   object is 16 + 2400 = 2416 bytes.

The size sits in the prefix in both forms, so a reader that does not know the
type can still step over the context: it is 8 × size bytes long. A
context holds words. Bytes that are no words are payload.
