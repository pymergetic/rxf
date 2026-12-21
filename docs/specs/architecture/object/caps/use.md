# Use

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
    <div class="caps-lane__label caps-lane__label--c7">caps 7</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--code caps-lane__group--span7">
        <div class="caps-lane__group-name">code</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--use caps-lane__fam--focus caps-lane__fam--span1">
          <div class="caps-lane__fam-name">use</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
</div>
```

Bit 6 of caps byte 7 (first extension) — `code.use.count`, a family of
the {doc}`code` group beside `binary`, `alias` and `edition`. The run
count is a code end: only what runs can be held by runners, and only
code objects pay the extension byte for it. The `edition` family
beside it is the way back: `code.edition.bind` on the Binary names the
Impl it was built for.

```
caps 7 bit 6   code.use.count   word: how many runners hold this object
```

Two mechanisms, two jobs:

| mechanism | job | holder | how long |
|---|---|---|---|
| gate lock ({doc}`../header`) | writer spinlock for one structure edit | a writer | one edit |
| `code.use.count` | keep a used object alive | every runner | the whole run |

The lock cannot hold a run: it is exclusive — one holder, and every
other writer on that object would wait for the whole run. The count is
not exclusive: many runners may hold the same object at once. The word
is a naturally aligned 8-byte word; pin and unpin are atomic fetch_add /
fetch_sub steps.

## The pin rule

- **pin:** `code.use.count +1`. The call does it as the very first thing
  after the resolve, before the jump — between resolve and jump an
  unhook must not lose the Binary.
- **unpin:** `code.use.count −1` on the way back. A run that does not return
  unpins when it ends.
- **unhook:** taking an object out of a ring or a pair list is always
  allowed. Freeing the bytes waits for count 0.
- **move:** compact and grow leave every object with count > 0 where it
  is. PIC bytes ({doc}`../../code`) make moving safe — but not under a
  running core.

Carriers today: the Binary (it runs) and the Impl (the edition a
runner resolved over). The seat pins `init` once and never unpins: the
first Binary stays alive for the life of the band.

## Where the word lands

The x86_64 Binary of `init` from {doc}`../../code`, running with two
holders:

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
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>2</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">code.use.count, at 32</div>
  </div>
  <div class="caps-bytes__seg fam--edition">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>85</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">code.edition.bind, at 40</div>
  </div>
</div>
```

Gate `85`: bit 2 names caps 1, bit 7 says an extension follows;
extension `08` bit 3 names caps 7. Caps 7 `d8` is bits 3, 4, 6 and 7:
`code.binary.arch`, `code.binary.entry`, `code.use.count` and
`code.edition.bind`. The words sit in bit order — `arch` at 16,
`entry` at 24, `code.use.count` at 32, `edition.bind` at 40 — then the
payload. The count is 2: two runners hold this Binary. Compact leaves it
where it is; an unhook that removes it from the pair list may happen,
the bytes stay until the count is back at 0.
