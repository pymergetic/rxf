# Code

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
      <div class="caps-lane__group caps-lane__group--ring caps-lane__group--span2">
        <div class="caps-lane__group-name">ring</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--inst caps-lane__fam--span2">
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
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c7">caps 7</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--code caps-lane__group--focus caps-lane__group--span8">
        <div class="caps-lane__group-name">code</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--source caps-lane__fam--span1">
          <div class="caps-lane__fam-name">source</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">text</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--include caps-lane__fam--span1">
          <div class="caps-lane__fam-name">include</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--binary caps-lane__fam--span3">
          <div class="caps-lane__fam-name">binary</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
            <div class="caps-lane__field">arch</div>
            <div class="caps-lane__field">entry</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--alias caps-lane__fam--span1">
          <div class="caps-lane__fam-name">alias</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--use caps-lane__fam--span1">
          <div class="caps-lane__fam-name">use</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--edition caps-lane__fam--span1">
          <div class="caps-lane__fam-name">edition</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">bind</div>
          </div>
        </div>
        </div>
      </div>
    </div>
  </div>
</div>
```

All eight bits of caps byte 7 (first extension) — group `code`, its
own byte. Six families: `source` is the unit, `include` is the
headers, `binary` is the machine code, `alias` is the slots, `use` is
the run count, `edition` is the way back. The `binary` family spans
both carriers like `tree` spans container and member: `count` sits on
the function Impl, `arch` and `entry` sit on the Binary. Types have no
code ({doc}`../../code`): a type Impl carries no `code` bit at all,
and everyday objects pay no extension byte for code they do not have.

The `edition` family is the back link of every code object that is
held: `code.edition.bind` on a Source, a Header or a Binary names the
function Impl this code object belongs to. Every holder/member pair of
the band has this wire — `tree.link.parent`, `version.impl.bind`,
`type.impl` — and code is no exception. A reader that holds one Binary
finds the function without walking the pair lists.

```
caps 7 bit 0   code.source.text     word: id of the Source of this edition
caps 7 bit 1   code.include.count   word: N headers, then N header ids
caps 7 bit 2   code.binary.count    word: N binaries, then N pairs of arch id and binary id
caps 7 bit 3   code.binary.arch     word: id of the arch this binary is built for
caps 7 bit 4   code.binary.entry    word: offset of the entry in the payload
caps 7 bit 5   code.alias.count     word: N slots, then N pairs of slot number and Impl id
caps 7 bit 6   code.use.count       word: how many runners hold this object
caps 7 bit 7   code.edition.bind    word: id of the Impl this code object belongs to
```

All three counts produce lists that follow the last word, in the same
count-then-ids rule as `inherit.bases.count` ({doc}`inherit`), in bit
order: first the `include` ids, then the `binary` pairs, then the
`alias` pairs. A count of 0 is still a word. Caps 5 keeps the everyday
words: {doc}`ring`.

## The door shape (round DS)

A door Impl — an intrinsic whose binary a composed CALL reaches
through its Face — carries four more words beside the code family,
on caps 8 ({doc}`bit-map` — *The door shape*): `code.door.argv`,
`code.door.answer`, `code.door.scratch` and `code.door.inout`.
They map the door's own C ABI onto the CALL step: how many argv
words cross as value words (positionally into rdx, rcx, r8, r9 —
rdi/rsi are always the band and its length, the runner's own),
how the answer maps back (rax into the result object, or
Scratch[0] with a nonzero rax refusing the call), where the
scratch out-pointer rides (the register after the value words;
the count word names how many words the runner answers, capped
at 16), and which argv word is written back after the call
(write's frontier). The words DESCRIBE an ABI the door already
carries — the C signature never changes; the shape words make
it legible to the runner. The seed's writer path rides them:
`mint_pool`, `write`, `take` and `save` each carry the four
words ({doc}`../../seed`).

## Who carries which end

| path | on | like |
|---|---|---|
| `code.source.text` | function Impl | `tree.link` — one id out to the unit |
| `code.include.count` | function Impl and Header | `inherit.bases.count` — count, then ids |
| `code.binary.count` | function Impl | `inherit.bases.count` — count, then arch+binary pairs |
| `code.alias.count` | intrinsic Impl | `inherit.bases.count` — count, then slot+Impl pairs |
| `code.binary.arch` | Binary | `tree.link` — names the arch object |
| `code.binary.entry` | Binary | `size` — a length inside the object |
| `code.use.count` | Binary | `hold.inst.count` — how many, without a ring |
| `code.edition.bind` | Source, Header, Binary | `version.impl.bind` — the way back to the Impl |
| `code.door.argv` | door Impl | `code.alias.count` — a shape word on the Impl |
| `code.door.answer` | door Impl | `code.alias.count` — a shape word on the Impl |
| `code.door.scratch` | door Impl | `code.alias.count` — a shape word on the Impl |
| `code.door.inout` | door Impl | `code.alias.count` — a shape word on the Impl |

An intrinsic Impl carries `code.source.text`, `code.include.count`,
`code.binary.count` and `code.alias.count`. A Binary carries
`code.binary.arch`, `code.binary.entry`, `code.use.count` and
`code.edition.bind`. A Header may carry `code.include.count` for the
headers it pulls in, and `code.edition.bind` names its Impl. A Source
carries `code.edition.bind`. A door Impl additionally carries the four
`code.door.*` shape words (caps 8). A composed function, a type Impl and
every instance carry no `code` bit.

**Law:** the source names the unit, the include names the headers, the
binary names the machine code, the alias names the slots, the use names
the runners, the edition names the holder, the door words name the ABI.
A slot points at an Impl,
never at a Face. Never the other way around: a Binary names no source,
an Impl names no arch.

## Where the words land

A function Impl of `init` with one header and three binaries:
`type.face`, `type.impl`, both inherit counters,
`version.impl.prev` / `next` / `bind`, `code.source.text`,
`code.include.count` with one id, `code.binary.count` with three pairs.

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>f5</b><i>1111 0101</i></span>
    </div>
    <div class="caps-bytes__cap">gate</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--ext">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>08</b><i>0000 1000</i></span>
    </div>
    <div class="caps-bytes__cap">ext</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c1">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>03</b><i>0000 0011</i></span>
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
  <div class="caps-bytes__seg caps-bytes__seg--c7">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>07</b><i>0000 0111</i></span>
    </div>
    <div class="caps-bytes__cap">caps 7</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>08</b><i>low</i></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
    </div>
    <div class="caps-bytes__cap">type.face: id 8</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>53</b><i>low</i></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
    </div>
    <div class="caps-bytes__cap">type.impl: id 85</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×2</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 24</div>
  </div>
  <div class="caps-bytes__seg fam--bases">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>0</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">bases.count, at 24</div>
  </div>
  <div class="caps-bytes__seg fam--reverse">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>0</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">reverse.count, at 32</div>
  </div>
  <div class="caps-bytes__seg fam--impl">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>85</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">prev, at 40</div>
  </div>
  <div class="caps-bytes__seg fam--impl">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>85</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">next, at 48</div>
  </div>
  <div class="caps-bytes__seg fam--impl">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>43</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">bind, at 56</div>
  </div>
  <div class="caps-bytes__seg fam--source">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>94</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">source.text, at 64</div>
  </div>
  <div class="caps-bytes__seg fam--include">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>1</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">include.count, at 72</div>
  </div>
  <div class="caps-bytes__seg fam--binary">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>3</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">binary.count, at 80</div>
  </div>
  <div class="caps-bytes__seg fam--include">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>93</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">include id 0, at 88</div>
  </div>
  <div class="caps-bytes__seg fam--binary">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>40</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">pair 0 arch, at 96</div>
  </div>
  <div class="caps-bytes__seg fam--binary">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>110</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">pair 0 binary, at 104</div>
  </div>
  <div class="caps-bytes__seg fam--binary">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>40</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">pair 1 arch, at 112</div>
  </div>
  <div class="caps-bytes__seg fam--binary">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>111</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">pair 1 binary, at 120</div>
  </div>
  <div class="caps-bytes__seg fam--binary">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>41</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">pair 2 arch, at 128</div>
  </div>
  <div class="caps-bytes__seg fam--binary">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>112</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">pair 2 binary, at 136</div>
  </div>
</div>
```

1. Gate `f5`: bit 2, bit 4, bit 5, bit 6 name caps 1, caps 3, caps 4,
   caps 5; bit 7 says an extension follows. Extension `08`: bit 3 names
   caps 7.
2. Caps 7 `07` is bits 0–2: `code.source.text`, `code.include.count`,
   `code.binary.count`. Caps 1 `03` is `type.face` + `type.impl`, caps 3
   `c0` is both inherit counters, caps 4 `f8` is `version.impl.prev`,
   `next`, `bind`.
3. The prefix is 22 bytes (header 6, Face id 8, Impl id 8), padded to 24.
   The words sit at 24, 32, 40, 48, 56, 64, 72, 80. `include.count` 1
   produces one id after the last word: header `95` at 88.
   `binary.count` 3 produces three pairs after that: `(40, 112)`,
   `(41, 113)`, `(42, 114)` at 96 to 136. The object is 144 bytes. The
   ids are the `init` objects of the {doc}`../../seed`.

A Binary carries the other two ends of the `binary` family beside its
payload:

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>85</b><i>1000 0101</i></span>
    </div>
    <div class="caps-bytes__cap">gate</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--ext">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>08</b><i>0000 1000</i></span>
    </div>
    <div class="caps-bytes__cap">ext</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c1">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>01</b><i>0000 0001</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c7">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>d8</b><i>1101 1000</i></span>
    </div>
    <div class="caps-bytes__cap">caps 7</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>09</b><i>low</i></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
    </div>
    <div class="caps-bytes__cap">type.face: id 9</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×4</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 16</div>
  </div>
  <div class="caps-bytes__seg fam--binary">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>40</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">binary.arch, at 16</div>
  </div>
  <div class="caps-bytes__seg fam--binary">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>0</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">binary.entry, at 24</div>
  </div>
  <div class="caps-bytes__seg fam--use">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>0</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">use.count, at 32</div>
  </div>
  <div class="caps-bytes__seg fam--edition">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>85</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">edition.bind, at 40</div>
  </div>
</div>
```

Gate `85`: bit 2 names caps 1, bit 7 says an extension follows;
extension `08` bit 3 names caps 7. Caps 7 `d8` is bits 3, 4, 6 and 7:
`code.binary.arch`, `code.binary.entry`, `code.use.count` and
`code.edition.bind`. The `edition.bind` word names Impl `85`, the
`init` Impl of the {doc}`../../seed` — the way back from the Binary
to the function it was built for.
The arch id `40` is `x86_64`. `code.binary.entry` is an offset into the
payload, so a call resolves the name at run time and lands at the entry
wherever the object sits in the band ({doc}`../../code`). The payload
follows the words.

## Lock while a binary is replaced

The gate lock bit ({doc}`../header`) holds the ring while a writer moves
`version.face.current` or hooks a new Binary: take the lock, move the
word, drop the lock. Holding a run is the job of {doc}`use`: the call
pins the Binary with `code.use.count +1` before the jump and unpins on the
way back.
