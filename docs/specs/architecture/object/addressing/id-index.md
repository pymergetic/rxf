# Index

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
    <div class="caps-lane__label caps-lane__label--c2">caps 2</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--alloc caps-lane__group--focus caps-lane__group--span8">
        <div class="caps-lane__group-name">alloc</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--identity caps-lane__fam--span4">
          <div class="caps-lane__fam-name">identity</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">me</div>
            <div class="caps-lane__field">prev</div>
            <div class="caps-lane__field">next</div>
            <div class="caps-lane__field">name_len</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--index caps-lane__fam--focus caps-lane__fam--span4">
          <div class="caps-lane__fam-name">index</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">size</div>
            <div class="caps-lane__field">count</div>
            <div class="caps-lane__field">prev</div>
            <div class="caps-lane__field">next</div>
          </div>
        </div>
        </div>
      </div>
    </div>
  </div>
</div>
```

Bits 4–7 of caps byte 2 — `index`, one end of `alloc` (with
{doc}`identity`): the id→offset tables. Caps 6 holds the group `band`
(`border`, `world`, `magic`). Version lives on caps 4.

```
bit 4   size      word: how many id/offset pairs the object has room for
bit 5   count     word: how many id/offset pairs it holds
bit 6   prev      word: absolute offset of the alloc object before it in the ring
bit 7   next      word: absolute offset of the alloc object after it in the ring
```

The four are the `index` words. The `size` of the `index` words is the room of
one table, not the band. `border`, `world` and `magic` are on
{doc}`../caps/groups` caps 6. The root is a border: it carries `border` there,
and its weight is the highest of every border in the band.

A band **offset** is an absolute number of bytes from the start of the band
(byte 0). It is not a delta to a neighbour, and it is not an id: an id
({doc}`identity`) stays the same when an object moves, an offset is rewritten.
Offset is the first of the three ways an object is addressed ({doc}`index`).
The world’s `offset` word is the physical address of the first byte of the
band. Physical address = `world.offset` + band offset.

## Alloc objects

An object with `size` and `count` is an **alloc object**: a table from ids to
absolute offsets. Its payload has room for `size` pairs of 16 bytes, an id
and then the band offset of the object that has it, and `count` of them are
in use. `prev` and `next` close the alloc objects into an ring by the same
kind of absolute offset, as the ids are closed in the circle of
{doc}`identity`. The root is the first one: its `prev` is the last alloc
object, and the `next` of the last is the root. With the root alone, both
point to the root itself.

The smallest table has 512 pairs. The root is the first table. In the
picture, as it is normally, no object was ever released: the root holds the
pairs of the ids 0 to 511, and the next id, 512, does not fit. The alloc
object that is made then holds its own pair and the pairs of the ids after it.
Once objects are released, the tables look different: a pair is gone and the
table has room, an id is used again, and the ids of a table need not run on
without a gap. The picture is not to scale:

```{raw} html
<div class="caps-band">
  <div class="caps-band__block" style="flex-grow: 150">
    <div class="caps-band__name">root</div>
    <div class="caps-band__size">id 0, 8344 bytes</div>
    <div class="caps-band__at">at 0</div>
  </div>
  <div class="caps-band__block caps-band__block--a" style="flex-grow: 90">
    <div class="caps-band__name">pymergetic</div>
    <div class="caps-band__size">id 1, 96 bytes</div>
    <div class="caps-band__at">at 8344</div>
  </div>
  <div class="caps-band__block caps-band__block--b" style="flex-grow: 80">
    <div class="caps-band__name">rxf</div>
    <div class="caps-band__size">id 2, 88 bytes</div>
    <div class="caps-band__at">at 8440</div>
  </div>
  <div class="caps-band__block caps-band__block--d" style="flex-grow: 110">
    <div class="caps-band__name">509 objects</div>
    <div class="caps-band__size">ids 3 to 511, 32576 bytes</div>
    <div class="caps-band__at">at 8528</div>
  </div>
  <div class="caps-band__block caps-band__block--c" style="flex-grow: 170">
    <div class="caps-band__name">alloc object</div>
    <div class="caps-band__size">id 512, 16456 bytes</div>
    <div class="caps-band__at">at 41104</div>
  </div>
</div>
<div class="caps-objs">
  <div class="caps-obj">
    <div class="caps-obj__head">
      <span class="caps-id">0</span>
      <span class="caps-obj__name">root</span>
      <span class="caps-obj__note">first alloc object, heaviest border</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--index">
        <span class="caps-obj__field">index.size</span>
        <span class="caps-obj__value">512</span>
      </div>
      <div class="caps-obj__row fam--index">
        <span class="caps-obj__field">index.count</span>
        <span class="caps-obj__value">512</span>
      </div>
      <div class="caps-obj__row fam--index">
        <span class="caps-obj__field">index.prev</span>
        <span class="caps-obj__value"><span class="caps-offset caps-offset--c">41104</span></span>
      </div>
      <div class="caps-obj__row fam--index">
        <span class="caps-obj__field">index.next</span>
        <span class="caps-obj__value"><span class="caps-offset caps-offset--c">41104</span></span>
      </div>
      <div class="caps-obj__row fam--border">
        <span class="caps-obj__field">border.weight</span>
        <span class="caps-obj__value">255</span>
      </div>
      <div class="caps-obj__row fam--border">
        <span class="caps-obj__field">border.reserve</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--world">
        <span class="caps-obj__field">world.offset</span>
        <span class="caps-obj__value">0x40000000</span>
      </div>
      <div class="caps-obj__row fam--world">
        <span class="caps-obj__field">world.size</span>
        <span class="caps-obj__value">0x10000000</span>
      </div>
      <div class="caps-obj__row fam--world">
        <span class="caps-obj__field">world.mint</span>
        <span class="caps-obj__value">513</span>
      </div>
      <div class="caps-obj__row fam--world">
        <span class="caps-obj__field">world.density</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--world">
        <span class="caps-obj__field">world.end</span>
        <span class="caps-obj__value"><span class="caps-id">40</span></span>
      </div>
      <div class="caps-obj__row fam--magic">
        <span class="caps-obj__field">band.magic.value</span>
        <span class="caps-obj__value">rxf0bj!</span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">pair 0</span>
        <span class="caps-obj__value"><span class="caps-id">0</span> at <span class="caps-offset">0</span></span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">pair 1</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">1</span> at <span class="caps-offset caps-offset--a">8344</span></span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">pair 2</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">2</span> at <span class="caps-offset caps-offset--b">8440</span></span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">pairs 3 to 510</span>
        <span class="caps-obj__value">…</span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">pair 511</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">511</span> at <span class="caps-offset caps-offset--d">41040</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">512</span>
      <span class="caps-obj__name">alloc object</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--index">
        <span class="caps-obj__field">index.size</span>
        <span class="caps-obj__value">1024</span>
      </div>
      <div class="caps-obj__row fam--index">
        <span class="caps-obj__field">index.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__row fam--index">
        <span class="caps-obj__field">index.prev</span>
        <span class="caps-obj__value"><span class="caps-offset">0</span></span>
      </div>
      <div class="caps-obj__row fam--index">
        <span class="caps-obj__field">index.next</span>
        <span class="caps-obj__value"><span class="caps-offset">0</span></span>
      </div>
      <div class="caps-obj__row fam--payload">
        <span class="caps-obj__field">pair 0</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">512</span> at <span class="caps-offset caps-offset--c">41104</span></span>
      </div>
    </div>
  </div>
</div>
```

1. `size` is 512, the room of the root, and `count` is 512 too: the root is full. A pair is the id and the offset: the object `2`
   stands at 8440, and the object `511`, the last one in the root, at 41040.
2. The root is the first alloc object. Its `next` is the offset 41104, where
   the second one stands, and its `prev` is 41104 too: the second one is also
   the last, so the ring closes on it.
3. The second one, id 512, has `size` 1024, twice as many as the root, and
   `count` 1: it uses one pair, its own. Its `prev` is 0, the offset
   of the root, and its `next` is 0 as well: after the last comes the root
   again.
4. Caps 6 carries the special words in order: `border`, `world`,
   `magic`. `world.offset` is 0x40000000; `world.size` is 0x10000000 (256 MiB).
   The object at offset 8344 lies at the physical address 0x40002098.
5. `border.weight` is 255: the root is the heaviest border, opening the root
   section. `border.reserve` names the room the root's OWN section wants
   behind its content (the seed carries a small real value — round S4).
   `world.mint` is 513; `world.end` names the closing border.
6. The sizes add up. The payload is 16 × `size`, 8192 bytes, and needs
   `body.payload.long`. The prefix is the gate, caps 1–3, the extension, caps 6,
   the type and an 8-byte length: 16 bytes. With 17 words of 8 bytes (three of
   identity, four of alloc, two of bag, two of border, five of
   world, one of magic) and the payload that makes 16 + 136 + 8192 = 8344.
   The alloc object `512` is 16 + 7 × 8 + 16384 = 16456: seven words, three of
   identity and four of index.

### Finding an id

To find the object `512`, a reader reads the pairs of the alloc objects, one
after another, instead of walking the whole band:

```{raw} html
<table class="caps-steps">
  <thead>
    <tr><th>step</th><th>reads at</th><th>last pair of the table</th><th>is 512 in it?</th><th>then</th></tr>
  </thead>
  <tbody>
    <tr>
      <td>1</td>
      <td><span class="caps-offset">0</span>, the root</td>
      <td>id 511</td>
      <td><span class="caps-verdict caps-verdict--again">no</span></td>
      <td>go to <code>next</code>, <span class="caps-offset caps-offset--c">41104</span></td>
    </tr>
    <tr>
      <td>2</td>
      <td><span class="caps-offset caps-offset--c">41104</span></td>
      <td>id 512</td>
      <td><span class="caps-verdict caps-verdict--ok">yes</span></td>
      <td>found: the object stands at 41104</td>
    </tr>
  </tbody>
</table>
```

A reader that comes back to the root has read every pair: an id that is in no
pair is not in the band.

An offset is only good until something moves. Whoever holds one across a
write holds a number that may now point into another object; ids do not have
that problem. When an object moves, its pair is rewritten.

### The pairs are sorted

The pairs are sorted by id, the smallest first, over all alloc objects
together: from the root on, every id of a table is smaller than every id of
the table after it. A reader that looks for an id walks the ring from the root
and stops at the first table whose last pair is not smaller than the id. Only
there it searches, by halving: a table of 1024 pairs costs 10 steps.

Ids are made in rising order, so a fresh id is larger than every other and its
pair is added at the end of the last table. Ids are used again only after the
counter has overflowed, but it must be possible, and then an id lands in the
middle; the mint door walks the counter past every id the index still resolves,
so it answers a free one. Its pair is inserted at its place: the pairs behind it
in that table move up by one place. When the table is full, its last pair moves
to the front of the next table, and so on, until a table has room; when even the
last table is full, a new alloc object is made for the pair that is left over.

When an object is released, its pair is removed and the pairs behind it in the
table move down by one place. The next table does not fill the gap: a table may
have room, and a later insert uses it.

### How the tables grow

An alloc object never grows. Its room is `size` pairs, a payload of
16 × `size` bytes, and `count` says how many of them are in use. When the last table is
full, a new alloc object is made behind it, as the last of the ring, and its
own pair is the first in it. The first table has 512 pairs and every one
after it has twice as many, up to 2^20 pairs, 16 MiB; from there on every new
table is as large as the last.

| table | pairs | payload | ids in all tables so far |
|---|---|---|---|
| 1, the root | 512 | 8 KiB | 512 |
| 2 | 1024 | 16 KiB | 1536 |
| 3 | 2048 | 32 KiB | 3584 |
| … | doubles | doubles | |
| 11 | 524288 | 8 MiB | 1048064 |
| 12 | 1048576 | 16 MiB | 2096640 |
| 13 and on | 1048576 | 16 MiB | +1048576 each |

The doubling keeps the ring short: a reader has to look at twelve tables at
most for two million ids.

### Where an alloc object stands

An alloc object is an object like the others: it stands in one section, and
the rule of the sections holds for it. It is made in the section of its
parent, never in a heavier one. There is no section of its own for the alloc
objects.

**The built state (round K1).** A ring member's parent is the ring's head —
the root — so the tables the save lays belong to the root's section. The
save makes them at the frontier, the writer's only fresh space (an object
laid, never a byte moved); the alloc rounds own the placement when
compaction learns to carry them. The owner's long-term law puts one table
behind each border — the section's own lookup room — a follow-up round
wires; the id→offset ring stays one ring today.

## The truth chain (round CH)

The owner's settled law of the addressing layer, in four parts:

1. **The chain is the truth.** The id circle (`identity.prev/next`,
   {doc}`identity`) and the linear walk (read `me`, step over by size) are
   the band's ground truth. A reader that needs certainty walks the chain;
   what the chain says IS the band.
2. **The index is speed, not truth.** In the normal mode the pairs are
   trusted 1:1 — looked up, answered, never re-checked; speed is the
   normal case. But its authority is derived: a HIT answers the ring, a
   MISS was never "the id is absent" — `lookup` falls to the chain
   (`index.chain`, the walk with no tables) before it refuses. Found
   there, the answer is the chain's; still absent, the honest refusal.
3. **Ultra-compact mode.** A band may ship without tables — the whole
   ring absent, the root carrying only the world words and the circle.
   `chain_lookup` answers every id on such a band, and `lookup` rides
   the same fallback. Ultra-compact is the exception, never the default.
4. **Repair mode.** A corrupt index heals from outside: `chain_verify`
   walks the chain and crosses it against the index, naming the first id
   the two disagree on; the chain's offset is the truth; a `save`
   rebuilds the index from the census and the band is whole again.

The whole-band table stays the compatibility law (the root answers every
id); the per-section tables stay range-jump accelerators; the chain
resolver is the floor under all of them — the reader that never needs a
single pair.

## The per-section tables (round P2A)

The owner's long-term law, wired: **one index table object per section
border** — root, bootstrap, core, stdlib, driver, os, original, state.
Each table:

- carries its section's ids, **sorted**, as ordinary id→offset pairs in
  the payload (the same pair law the root's whole-band table follows);
- carries the **range words** `alloc.index.range.low` / `high` (caps 8
  bits 0–1) naming the id span it serves — the smallest and the largest
  id of its section's objects, the table's own id included (a table is
  an object of its section like every other);
- lays **inside its own section**, the last object before the next
  border — the section's own lookup room behind its content.

**Temp and the closing border carry no table.** Temp's objects are
transient — a restart forgets them, so a table over them would name
pairs the next boot cannot trust; the closing border owns nothing
(behind it is nothing). The decision is the format's own law, not a
stub: the two sections' lookups ride the root's whole-band table.

**The reader's range jump.** `lookup` walks the ring as before — the
root's whole-band table first (it answers every id: the compatibility
law, and id-range queries stay whole-band questions). A table that
carries the range words may be **skipped** when the probe's id sits
outside its span: the sortedness law lets the bounds be trusted (a
pair the range excludes is not there). A table without the range
words keeps the old semantics exactly — every pair scanned. The
seed's tables are NOT ring members (their `index.prev/next` stay 0):
the range jump is how a reader finds them, the ring is how it
compatibly answers everything.

## The placeholder mint (round P2A)

A CPU that will mint many objects does not walk the world per id. It
draws them from a **pool**: a register object (temp, weight 80 —
light, short-lived, built for this) that names a **placeholder
series**. The whole reserve lives ON THE BAND, never in RAM lists —
the census is the band's own truth.

**The register's shape** — plain words on a temp-section object:

| word | says |
|---|---|
| `hold.inst.head` | the id of the series' first placeholder |
| `hold.inst.count` | how many placeholders the series holds |
| `ring.inst.next` | the cursor: the next id the pool hands out |

**The placeholder's shape** — a real object (a reserved id without an
object would break the no-gap law: the walk is gate-to-gate):
`alloc.identity.me`, the circle words `identity.prev/next` (round CH —
the placeholder is a band citizen of the id circle like every object),
and the **owner word** `alloc.placeholder.owner` (caps 8 bit 3) naming
the register — the ownership is bilateral, like the team law: the
register's words name the series, every placeholder names the
register back. The ring self-words (`ring.inst.prev/next`) retired
with round CH's diet: the owner word alone identifies a series member
(`take` refuses anything without caps 8 bit 3, the register's words
name the series), and no reader ever walked the self-words. The
placeholders carry NO name bytes — display routes by id (the viewer's
`#id` route).

**The doors** (`index.mint_pool`, `index.fill`, `index.take`):

- **fill** lays a fresh series behind the temp frontier — a batch
  write of real placeholder objects, then one root edit per id (the
  `world.mint` move rides the wrap-safe mint: an id the index knows
  is walked past) — and rebinds the register's three words.
- **mint_pool** draws n ids: the cursor walks, `world.mint` stays —
  the draw is the register's own edit, no root lock. Drawn ids stay
  drawn: a draw past the series' tail refuses (the caller fills
  first), an unused tail stays for the same register's next fill or
  is compacted away by the alloc rounds — a series never leaks.
- **take** is the consume path: a real object takes a placeholder's
  id. The move follows the lock protocol exactly — new bytes first
  (the real object lands at its destination WITH the placeholder's
  id, no owner word: it is real now), the index pair flips last, and
  the placeholder's old bytes become the hole shape (`body.trash`,
  the anchor kept) — the walk stays gate-to-gate over the freed
  room. Locks in ascending id order: placeholder + destination.

The seed carries the proof: one register (a proof register — the
async runners create theirs at run start) and its 8-placeholder
series in temp.

## A border: weight and reserve

Only borders carry weight. The band is sorted by the weight of its borders,
heaviest first. A **border** OPENS its section (the section-opener law): the
part of the band between a border and the next one is that border's section.
An object of a heavy section is never the child of an object of a lighter
one. Normal objects have no weight word.

The root is a border. Its weight is the highest of every border in the band,
so it stands at the start and opens the root section. The band always has an
end border as well: the **closing border**, weight 0, standing behind the
lightest section's content — behind it is nothing. Its reserve is exactly 0,
the one place where 0 is semantic, not missing: no section follows, no room
is wanted.

Free room behind a section's content lets its objects grow without
allocating again and again. Two things are told apart: the **reserve** is
the wanted size of that room, a word on the border that OPENS the section —
the room its OWN section wants behind its content; the **room** is what is
actually there, and follows from the offsets. The alloc doors consult the
reserve of the section they place INTO.

> **Wiring status (round CH's honest matrix).** The reserve is
> WRITTEN — the seed's borders all carry their word (round S4) — but
> no alloc door consults it yet: `alloc.make`'s hole search takes the
> first fit and `alloc.compact` pulls to the frontier, neither reads
> the word. The bit, the writer and the docs' law stay; the reader is
> the alloc round that owns placement policy.

```{raw} html
<div class="caps-band">
  <div class="caps-band__block caps-band__block--e" style="flex-grow: 104">
    <div class="caps-band__name">border</div>
    <div class="caps-band__size">104 bytes</div>
    <div class="caps-band__at">at 400</div>
  </div>
  <div class="caps-band__block caps-band__block--c" style="flex-grow: 80">
    <div class="caps-band__name">X</div>
    <div class="caps-band__size">80 bytes</div>
    <div class="caps-band__at">at 504</div>
  </div>
  <div class="caps-band__block caps-band__block--d" style="flex-grow: 72">
    <div class="caps-band__name">Y</div>
    <div class="caps-band__size">72 bytes</div>
    <div class="caps-band__at">at 584</div>
  </div>
  <div class="caps-band__block caps-band__block--room" style="flex-grow: 56">
    <div class="caps-band__name">room</div>
    <div class="caps-band__size">56 bytes</div>
    <div class="caps-band__at">at 656</div>
  </div>
</div>
<div class="caps-objs">
  <div class="caps-obj caps-obj--e">
    <div class="caps-obj__head">
      <span class="caps-obj__name">border</span>
      <span class="caps-obj__note">opens the section X, Y</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--border">
        <span class="caps-obj__field">border.weight</span>
        <span class="caps-obj__value">192</span>
      </div>
      <div class="caps-obj__row fam--border">
        <span class="caps-obj__field">border.reserve</span>
        <span class="caps-obj__value">35</span>
      </div>
    </div>
  </div>
</div>
```

1. The border at 400 OPENS the section: its content is `X` and `Y`, the part
   of the band between this border and the next one.
2. `Y` ends at 584 + 72 = 656. The next border stands at 712. The room
   between is 712 − 656 = 56 bytes.
3. `weight` is 192: this border stands after every border of a heavier weight
   and before every border of a lighter one.
4. `reserve` is 35: the room its OWN section wants behind its content is
   wanted to be 35 percent of the used size of the section,
   80 + 72 = 152 bytes, so about 53. The word is the intention.
   The 56 bytes that are there are the fact.
