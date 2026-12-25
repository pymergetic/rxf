# Groups

Bits that belong together share one caps byte, so a whole group can stay off
at no cost. The top row is the gate. Its switches are no caps bytes: they
decide which caps bytes exist, and each carries the colour of the byte it
turns on. Below the gate are caps 1 to 5. Each small cell is one bit; a block
is one family of fields.

## Gate caps

```{raw} html
<div class="caps-lane">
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
    <div class="caps-lane__label caps-lane__label--gate">gate</div>
    <div class="caps-lane__bits">
      <div class="caps-switch">
        <span class="caps-switch__name">anchor</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">always 1</span>
      </div>
      <div class="caps-switch">
        <span class="caps-switch__name">lock</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">locked</span>
      </div>
      <div class="caps-switch caps-switch--c1">
        <span class="caps-switch__name">caps 1</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--c2">
        <span class="caps-switch__name">caps 2</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--c3">
        <span class="caps-switch__name">caps 3</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--c4">
        <span class="caps-switch__name">caps 4</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--c5">
        <span class="caps-switch__name">caps 5</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch">
        <span class="caps-switch__name">ext</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">follows</span>
      </div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c1">caps 1</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--header caps-lane__group--span4">
        <div class="caps-lane__group-name">header</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--type caps-lane__fam--span2">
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
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c2">caps 2</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--alloc caps-lane__group--span8">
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
        <div class="caps-lane__fam caps-lane__fam--index caps-lane__fam--span4">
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
      <div class="caps-lane__group caps-lane__group--access caps-lane__group--span1">
        <div class="caps-lane__group-name">access</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--control caps-lane__fam--span1">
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
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c4">caps 4</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--version caps-lane__group--span6">
        <div class="caps-lane__group-name">version</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--face caps-lane__fam--span3">
          <div class="caps-lane__fam-name">face</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">head</div>
            <div class="caps-lane__field">count</div>
            <div class="caps-lane__field">current</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--impl caps-lane__fam--span3">
          <div class="caps-lane__fam-name">impl</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">prev</div>
            <div class="caps-lane__field">next</div>
            <div class="caps-lane__field">bind</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--hold caps-lane__group--span2">
        <div class="caps-lane__group-name">hold</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--inst caps-lane__fam--span2">
          <div class="caps-lane__fam-name">inst</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">head</div>
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        </div>
      </div>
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
      <div class="caps-lane__group caps-lane__group--layout caps-lane__group--span6">
        <div class="caps-lane__group-name">layout</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--layout caps-lane__fam--span6">
          <div class="caps-lane__fam-name">layout</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">width</div>
            <div class="caps-lane__field">field.count</div>
            <div class="caps-lane__field">offset</div>
            <div class="caps-lane__field">ref.face</div>
            <div class="caps-lane__field">ref.impl</div>
            <div class="caps-lane__field">marker</div>
          </div>
        </div>
        </div>
      </div>
    </div>
  </div>
</div>
```

## Extension caps

The first extension byte switches caps 6 to 10; byte k switches caps 5k+1 to
5k+5. Its bits 0 and 1 are always 0. Caps 6 is the special-object byte: the group `band`
(`border`, `world`, `magic`). Caps 7 is the code byte: the
group `code` ({doc}`code`), including `code.use.count`, the run count.
Gate caps 1–5 stay free for
everyday and chaos objects; only root, borders and code objects pay the
extension byte.
`density` is the general policy for how tight the band stays;
`border.reserve` still works per section, on the border that opens it.
`end` is the id of the last border, so the band always names its closing
border. The default section follows from the parent / container in the
tree, not from a world word.

> **Wiring status (round CH's honest matrix, round IN's update).**
> `world.density` is
> UNWIRED today: no door writes a non-zero word and no door reads it —
> the compaction round that would tighten bands to a policy is the
> round that wires it. `border.reserve` is WRITTEN by the seed (every
> border carries its word, round S4) but no reader consults it yet:
> `alloc.make`'s hole search takes the first fit, the reserve is the
> policy a later alloc round wires. Neither bit changes in this round
> (the caps spellings stay; the promise is named, not struck).
> `inherit.bases.count` and `inherit.reverse.count` LEAVE the matrix
> in round IN: the lower door writes both (the class head's bases
> clause lays the pairs and increments every base's reverse count in
> the same transaction), the print door reads the pair list back
> (`class Echo(Base):`), and the release door decrements — the
> inheritance axis is LIVE end to end.

```{raw} html
<div class="caps-lane">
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
    <div class="caps-lane__label caps-lane__label--gate">ext 1</div>
    <div class="caps-lane__bits">
      <div class="caps-switch caps-switch--off">
        <span class="caps-switch__name">0</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">not a gate</span>
      </div>
      <div class="caps-switch caps-switch--off">
        <span class="caps-switch__name">0</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">reserved</span>
      </div>
      <div class="caps-switch caps-switch--cx">
        <span class="caps-switch__name">caps 6</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--cx caps-switch--dashed">
        <span class="caps-switch__name">caps 7</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--cx caps-switch--dashed">
        <span class="caps-switch__name">caps 8</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--cx caps-switch--dashed">
        <span class="caps-switch__name">caps 9</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--cx caps-switch--dashed">
        <span class="caps-switch__name">caps 10</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch">
        <span class="caps-switch__name">more</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">next ext byte</span>
      </div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c6">caps 6</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--band caps-lane__group--span8">
        <div class="caps-lane__group-name">band</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--border caps-lane__fam--span2">
          <div class="caps-lane__fam-name">border</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">weight</div>
            <div class="caps-lane__field">reserve</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--world caps-lane__fam--span5">
          <div class="caps-lane__fam-name">world</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">offset</div>
            <div class="caps-lane__field">size</div>
            <div class="caps-lane__field">mint</div>
            <div class="caps-lane__field">density</div>
            <div class="caps-lane__field">end</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--magic caps-lane__fam--span1">
          <div class="caps-lane__fam-name">magic</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">value</div>
          </div>
        </div>
        </div>
      </div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c7">caps 7</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--code caps-lane__group--span8">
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
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c6">caps 8</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--index caps-lane__group--span2">
        <div class="caps-lane__group-name">index</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--index caps-lane__fam--span2">
          <div class="caps-lane__fam-name">range</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">low</div>
            <div class="caps-lane__field">high</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--tier caps-lane__group--span1">
        <div class="caps-lane__group-name">tier</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--tier caps-lane__fam--span1">
          <div class="caps-lane__fam-name">code</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">word</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--alloc caps-lane__group--span1">
        <div class="caps-lane__group-name">alloc</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--placeholder caps-lane__fam--span1">
          <div class="caps-lane__fam-name">placeholder</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">owner</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c6">caps 9</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c6">caps 10</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
</div>
```

```
bit 0   band.border.weight   word: weight of a border; heaviest first; root highest
bit 1   band.border.reserve   word: free room wanted behind the border's OWN section content
bit 2   band.world.offset    word: physical address of the first byte of the band
bit 3   band.world.size      word: size of the band in bytes
bit 4   band.world.mint      word: next fresh id (still checked against the alloc tables)
bit 5   band.world.density   word: general how tight the band stays; borders refine per section
bit 6   band.world.end       word: id of the last border
bit 7   band.magic.value     word: the stamp (root)
```

The root carries all of caps 6. Other borders carry `border` (and need
the extension). Caps 7 is the code byte: the group `code` with its four
families ({doc}`code`). Caps 8 carries the index ranges
(`alloc.index.range.low/high`), the tier mark (`tier.code.word`)
and the placeholder ownership (`alloc.placeholder.owner`) — round
P2A, beside the code byte. Caps 9–10 stay free for now.

### The world words are the band's own metadata

`band.world.*` is what a packed image says about itself and its
loader:

- `world.offset` — where the band's first byte sits in physical
  memory. What a loader leaves **in front** of the band (a bootloader
  header, a firmware stub) is the loader's space: the band names where
  it ends (`world.offset`) and never moves into it. A seat that needs
  the loader's bytes reads them from below `world.offset` at its own
  risk — the band guarantees nothing about them.
- `world.size` — the size of the band. **Resizing is a root edit**:
  when the init machinery learns the machine's memory, `world.size`
  rises (or the band relocates whole) under the root's gate lock; the
  sections stretch toward the new frontier like elastic bands, and
  every object moves by the ordinary lock protocol (id order, new
  bytes first). A band is never edited in place toward a new
  physical address — **relocation makes a new band and frees the
  old**, one alloc under the same protocol.
- `world.mint`, `world.density`, `world.end` — as before: the id
  frontier, the tightness policy, the closing border.

Nothing else in the format describes the loader: the image is
self-contained from `world.offset` onward, and the two words before
it (`magic` above all) let a seat find the band inside anything a
loader hands it.

## Shapes

Typical objects turn only some caps bytes on. Each shape lists the bytes it
needs and, inside each byte, the complete field paths it uses. The
`source`, `header` and `binary` shapes are the code objects of a function
Impl; the `run` shape is the exception of the floor: the machine stack
of one intrinsic call, one instance per call, created in the `temp`
section. Composed functions are stackless — no binary, no run. A brace
group lists the sibling fields of one family (`tree.item.{prev,next}`);
for a length pair (`{short,long}`) exactly one of the two encodings is
set. Family colours match the lanes above; the left edge of a byte
block marks which caps byte it is. A dashed tag is optional. Hover the
**shape name** for a sample object on the wire: gate and caps bitmaps,
then each region with the bit that activates it.

There is only one `body.payload` per object. When a shape pairs it with
`alloc.index`, that payload **is** the id→offset pairs — nothing else may
use it on the same object. The overview marks `alloc.index` with a framed
payload badge so a second payload meaning is visible as a conflict.

The root and further index objects carry `alloc.index` (size, count, prev, next).
Caps 6 is special: only the root carries full `band` (`world`) and
usually `magic`; the root is a border too and carries `border` with the
highest weight. Other borders carry `border` on caps 6 as well. `magic`
is its own family inside `band` so other objects may stamp later. Everyday objects stay
on caps 1–5 and never pay the extension.

```{raw} html
<div class="caps-shapes">
  <div class="caps-shape">
    <div class="caps-shape__name">value</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.{face,impl}</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload.{short,long}</span>
        <span class="caps-shape__swap">↔</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--5">
        <span class="caps-shape__byte-label">caps 5</span>
        <span class="caps-shape__tag caps-shape__tag--ring">ring.inst.{prev,next}</span>
      </div>
    </div>
    <template class="caps-shape__wire">
      <div class="caps-bytes">
        <div class="caps-bytes__seg caps-bytes__seg--gate">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>45</b><i>0100 0101</i></span></div>
          <div class="caps-bytes__cap">gate · bit2 + bit6 → caps 1 + caps 5</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c1">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>53</b><i>0101 0011</i></span></div>
          <div class="caps-bytes__cap">caps 1 · type.face + type.impl + body.payload.short + body.trash.short</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c5">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>03</b><i>0000 0011</i></span></div>
          <div class="caps-bytes__cap">caps 5 · ring.inst.{prev,next}</div>
        </div>
        <div class="caps-bytes__seg fam--type">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--word"><b>face</b><i>id 23</i></span></div>
          <div class="caps-bytes__cap">← bit0 type.face</div>
        </div>
        <div class="caps-bytes__seg fam--type">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--word"><b>impl</b><i>id 30</i></span></div>
          <div class="caps-bytes__cap">← bit1 type.impl</div>
        </div>
        <div class="caps-bytes__seg fam--payload">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>03</b></span></div>
          <div class="caps-bytes__cap">← bit4 body.payload.short</div>
        </div>
        <div class="caps-bytes__seg fam--trash">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>00</b></span></div>
          <div class="caps-bytes__cap">← bit6 body.trash.short</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--pad">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>00</b><i>×4</i></span></div>
          <div class="caps-bytes__cap">pad to 24</div>
        </div>
        <div class="caps-bytes__seg fam--ring">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--word"><b>prev</b><i>8 bytes</i></span></div>
          <div class="caps-bytes__cap">← bit0 ring.inst.prev</div>
        </div>
        <div class="caps-bytes__seg fam--ring">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--word"><b>next</b><i>8 bytes</i></span></div>
          <div class="caps-bytes__cap">← bit1 ring.inst.next</div>
        </div>
        <div class="caps-bytes__seg fam--payload">
          <div class="caps-bytes__cells">
            <span class="caps-bytes__cell"><b>72</b><i>r</i></span>
            <span class="caps-bytes__cell"><b>78</b><i>x</i></span>
            <span class="caps-bytes__cell"><b>66</b><i>f</i></span>
          </div>
          <div class="caps-bytes__cap">payload</div>
        </div>
      </div>
    </template>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">item</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.{face,impl}</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload.{short,long}</span>
        <span class="caps-shape__swap">↔</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity.{me,prev,next,name_len}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--item">tree.item.{prev,next}</span>
        <span class="caps-shape__tag caps-shape__tag--link">tree.link.parent</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--5">
        <span class="caps-shape__byte-label">caps 5</span>
        <span class="caps-shape__tag caps-shape__tag--ring">ring.inst.{prev,next}</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">module</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.face</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity.{me,prev,next,name_len}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--bag">tree.bag.{head,count}</span>
        <span class="caps-shape__tag caps-shape__tag--item">tree.item.{prev,next}</span>
        <span class="caps-shape__tag caps-shape__tag--link">tree.link.parent</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--face">version.face.{head,count,current}</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">object</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity.{me,prev,next,name_len}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--bag caps-shape__tag--opt">tree.bag.{head,count}</span>
        <span class="caps-shape__tag caps-shape__tag--item">tree.item.{prev,next}</span>
        <span class="caps-shape__tag caps-shape__tag--link">tree.link.parent</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--face">version.face.{head,count,current}</span>
      </div>
    </div>
    <span class="caps-shape__note">root Face: no type of its own, no inherit bit</span>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">impl</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.{face,impl}</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity.{me,prev,next,name_len}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--bases">inherit.bases.count</span>
        <span class="caps-shape__tag caps-shape__tag--reverse">inherit.reverse.count</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--impl">version.impl.{prev,next,bind}</span>
        <span class="caps-shape__tag caps-shape__tag--hold">hold.inst.{head,count}</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">intrinsic impl</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.{face,impl}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--bases">inherit.bases.count</span>
        <span class="caps-shape__tag caps-shape__tag--reverse">inherit.reverse.count</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--impl">version.impl.{prev,next,bind}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--6">
        <span class="caps-shape__byte-label">caps 7</span>
        <span class="caps-shape__tag caps-shape__tag--source">code.source.text</span>
        <span class="caps-shape__tag caps-shape__tag--include">code.include.count</span>
        <span class="caps-shape__tag caps-shape__tag--binary">code.binary.count</span>
        <span class="caps-shape__tag caps-shape__tag--alias">code.alias.count</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">field</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.{face,impl}</span>
        <span class="caps-shape__tag caps-shape__tag--size caps-shape__tag--opt">size.{short,long}</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity.{me,prev,next,name_len}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--item">tree.item.{prev,next}</span>
        <span class="caps-shape__tag caps-shape__tag--link">tree.link.parent</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--5">
        <span class="caps-shape__byte-label">caps 5</span>
        <span class="caps-shape__tag caps-shape__tag--ring">ring.inst.{prev,next}</span>
        <span class="caps-shape__tag caps-shape__tag--layout">layout.offset</span>
        <span class="caps-shape__tag caps-shape__tag--layout">layout.ref.{face,impl}</span>
        <span class="caps-shape__tag caps-shape__tag--layout">layout.marker</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">struct impl</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.{face,impl}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity.{me,prev,next,name_len}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--bases">inherit.bases.count</span>
        <span class="caps-shape__tag caps-shape__tag--reverse">inherit.reverse.count</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--impl">version.impl.{prev,next,bind}</span>
        <span class="caps-shape__tag caps-shape__tag--hold">hold.inst.{head,count}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--5">
        <span class="caps-shape__byte-label">caps 5</span>
        <span class="caps-shape__tag caps-shape__tag--layout">layout.width</span>
        <span class="caps-shape__tag caps-shape__tag--layout">layout.field.count</span>
      </div>
    </div>
    <span class="caps-shape__note">a struct's Impl: the layout edition — width and the field list; its field children carry the other ends</span>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">border</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.face</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity.{me,prev,next,name_len}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--item">tree.item.{prev,next}</span>
        <span class="caps-shape__tag caps-shape__tag--link">tree.link.parent</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--6">
        <span class="caps-shape__byte-label">caps 6</span>
        <span class="caps-shape__tag caps-shape__tag--border">band.border.{weight,reserve}</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">binary</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.face</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--6">
        <span class="caps-shape__byte-label">caps 7</span>
        <span class="caps-shape__tag caps-shape__tag--binary">code.binary.{arch,entry}</span>
        <span class="caps-shape__tag caps-shape__tag--use">code.use.count</span>
        <span class="caps-shape__tag caps-shape__tag--edition">code.edition.bind</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">source</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.{face,impl}</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--6">
        <span class="caps-shape__byte-label">caps 7</span>
        <span class="caps-shape__tag caps-shape__tag--edition">code.edition.bind</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">header</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.{face,impl}</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--6">
        <span class="caps-shape__byte-label">caps 7</span>
        <span class="caps-shape__tag caps-shape__tag--include">code.include.count</span>
        <span class="caps-shape__tag caps-shape__tag--edition">code.edition.bind</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">run</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.{face,impl}</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--5">
        <span class="caps-shape__byte-label">caps 5</span>
        <span class="caps-shape__tag caps-shape__tag--ring">ring.inst.{prev,next}</span>
      </div>
    </div>
    <span class="caps-shape__note">instance of run · machine stack of one intrinsic call · temp section, lightest weight · the stackless exception</span>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">root</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.face</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload.{short,long}</span>
        <span class="caps-shape__swap">↔</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity.{me,prev,next,name_len}</span>
        <span class="caps-shape__claim" title="body.payload is the id→offset pairs; no second use on this object">
          <span class="caps-shape__tag caps-shape__tag--index">alloc.index.{size,count,prev,next}</span>
          <span class="caps-shape__claim-badge caps-shape__tag--payload">payload</span>
        </span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--bag">tree.bag.{head,count}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--6">
        <span class="caps-shape__byte-label">caps 6</span>
        <span class="caps-shape__tag caps-shape__tag--border">band.border.{weight,reserve}</span>
        <span class="caps-shape__tag caps-shape__tag--world">band.world.{offset,size,mint,density,end}</span>
        <span class="caps-shape__tag caps-shape__tag--magic">band.magic.value</span>
      </div>
    </div>
    <template class="caps-shape__wire">
      <div class="caps-bytes">
        <div class="caps-bytes__seg caps-bytes__seg--gate">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>9d</b><i>1001 1101</i></span></div>
          <div class="caps-bytes__cap">gate · caps 1–3 + ext</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--ext">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>04</b><i>0000 0100</i></span></div>
          <div class="caps-bytes__cap">ext · bit2 → caps 6</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c1">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>21</b><i>…</i></span></div>
          <div class="caps-bytes__cap">caps 1 · type.face + body.payload.long</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c2">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>ff</b><i>…</i></span></div>
          <div class="caps-bytes__cap">caps 2 · alloc.identity + alloc.index</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c3">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>03</b><i>…</i></span></div>
          <div class="caps-bytes__cap">caps 3 · tree.bag.{head,count}</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c6">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>ff</b><i>…</i></span></div>
          <div class="caps-bytes__cap">caps 6 · band.border + band.world + band.magic.value</div>
        </div>
        <div class="caps-bytes__seg fam--index">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--wide"><b>words…</b><i>then pairs</i></span></div>
          <div class="caps-bytes__cap">index claims body.payload</div>
        </div>
      </div>
    </template>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">index</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type.face</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload.{short,long}</span>
        <span class="caps-shape__swap">↔</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash.{short,long}</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity.{me,prev,next,name_len}</span>
        <span class="caps-shape__claim" title="body.payload is the id→offset pairs; no second use on this object">
          <span class="caps-shape__tag caps-shape__tag--index">alloc.index.{size,count,prev,next}</span>
          <span class="caps-shape__claim-badge caps-shape__tag--payload">payload</span>
        </span>
      </div>
    </div>
    <template class="caps-shape__wire">
      <div class="caps-bytes">
        <div class="caps-bytes__seg caps-bytes__seg--gate">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>0d</b><i>0000 1101</i></span></div>
          <div class="caps-bytes__cap">gate · caps 1+2</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c1">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>21</b><i>0010 0001</i></span></div>
          <div class="caps-bytes__cap">caps 1 · type.face + body.payload.long</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c2">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>f1</b><i>1111 0001</i></span></div>
          <div class="caps-bytes__cap">caps 2 · alloc.identity.me + alloc.index</div>
        </div>
        <div class="caps-bytes__seg fam--type">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--word"><b>face</b><i>«index»</i></span></div>
          <div class="caps-bytes__cap">← bit0 type.face</div>
        </div>
        <div class="caps-bytes__seg fam--payload">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--word"><b>len</b><i>16×size</i></span></div>
          <div class="caps-bytes__cap">← bit5 body.payload.long</div>
        </div>
        <div class="caps-bytes__seg fam--identity">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--word"><b>me</b></span></div>
          <div class="caps-bytes__cap">← bit0 alloc.identity.me</div>
        </div>
        <div class="caps-bytes__seg fam--index">
          <div class="caps-bytes__cells">
            <span class="caps-bytes__cell caps-bytes__cell--word"><b>size</b></span>
            <span class="caps-bytes__cell caps-bytes__cell--word"><b>count</b></span>
            <span class="caps-bytes__cell caps-bytes__cell--word"><b>prev</b></span>
            <span class="caps-bytes__cell caps-bytes__cell--word"><b>next</b></span>
          </div>
          <div class="caps-bytes__cap">← bits 4–7 alloc.index.{size,count,prev,next} · claims payload</div>
        </div>
        <div class="caps-bytes__seg fam--payload">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--wide"><b>pairs</b><i>id → offset</i></span></div>
          <div class="caps-bytes__cap">body.payload</div>
        </div>
      </div>
    </template>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">hole</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash.{short,long}</span>
      </div>
    </div>
    <template class="caps-shape__wire">
      <div class="caps-bytes">
        <div class="caps-bytes__seg caps-bytes__seg--gate">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>05</b><i>0000 0101</i></span></div>
          <div class="caps-bytes__cap">gate · bit2 → caps 1</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c1">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>40</b><i>0100 0000</i></span></div>
          <div class="caps-bytes__cap">caps 1 · body.trash.short only</div>
        </div>
        <div class="caps-bytes__seg fam--trash">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>10</b><i>16 B</i></span></div>
          <div class="caps-bytes__cap">← bit6 body.trash.short</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--pad">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>00</b><i>×5</i></span></div>
          <div class="caps-bytes__cap">pad to 8</div>
        </div>
        <div class="caps-bytes__seg fam--trash">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--wide"><b>trash</b><i>16 bytes</i></span></div>
          <div class="caps-bytes__cap">never read</div>
        </div>
      </div>
    </template>
  </div>
</div>
```
