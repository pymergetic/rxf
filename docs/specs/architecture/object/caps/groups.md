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
        <div class="caps-lane__fam caps-lane__fam--reserve caps-lane__fam--span2">
          <div class="caps-lane__fam-name">reserve</div>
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
      <div class="caps-lane__group caps-lane__group--access caps-lane__group--span2">
        <div class="caps-lane__group-name">access</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--acl caps-lane__fam--span2">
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
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c4">caps 4</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--version caps-lane__group--span6">
        <div class="caps-lane__group-name">version</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--hub caps-lane__fam--span2">
          <div class="caps-lane__fam-name">hub</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">head</div>
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--rev caps-lane__fam--span2">
          <div class="caps-lane__fam-name">rev</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">prev</div>
            <div class="caps-lane__field">next</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--current caps-lane__fam--span1">
          <div class="caps-lane__fam-name">current</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">impl</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--bind caps-lane__fam--span1">
          <div class="caps-lane__fam-name">bind</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">face</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c5">caps 5</div>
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

## Extension caps

The first extension byte switches caps 6 to 10; byte k switches caps 5k+1 to
5k+5. Its bits 0 and 1 are always 0. Caps 6 is the special-object byte: the group `band`
(`border`, `world`) and standalone `magic`. Gate caps 1–5 stay free for
everyday and chaos objects; only root and borders pay the extension byte.
`density` is the general policy for how tight the band stays;
`border.reserve` still works per section, toward the border that ends it.
`end` is the id of the last border, so the band always names its closing
border. There is no `home`: the default section follows from the parent /
container in the tree, not from a world word.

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
      <div class="caps-lane__group caps-lane__group--band caps-lane__group--span7">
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
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c6">caps 7</div>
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
    <div class="caps-lane__label caps-lane__label--c6">caps 8</div>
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
bit 0   border.weight   word: weight of a border; heaviest first; root highest
bit 1   border.reserve  word: free room wanted in front of a border
bit 2   world.offset    word: physical address of the first byte of the band
bit 3   world.size      word: size of the band in bytes
bit 4   world.mint      word: next fresh id (still checked against the alloc tables)
bit 5   world.density   word: general how tight the band stays; borders refine per section
bit 6   world.end       word: id of the last border
bit 7   magic.value     word: the stamp (root)
```

The root carries all of caps 6. Other borders carry `border` (and need the
extension). Caps 7–10 stay free for now.

## Shapes

Typical objects turn only some caps bytes on. Each shape lists the bytes it
needs and, inside each byte, the families it uses. Family colours match the
lanes above; the left edge of a byte block marks which caps byte it is. A
dashed tag is optional. Hover the **shape name** for a sample object on the
wire: gate and caps bitmaps, then each region with the bit that activates it.

There is only one `body.payload` per object. When a shape pairs it with
`alloc.index`, that payload **is** the id→offset pairs — nothing else may
use it on the same object. The overview marks `alloc.index` with a framed
payload badge so a second payload meaning is visible as a conflict.

The root and further index objects carry `alloc.index` (size, count, prev, next).
Caps 6 is special: only the root carries full `band` (`world`) and
usually `magic`; the root is a border too and carries `border` with the
highest weight. Other borders carry `border` on caps 6 as well. `magic`
is its own family so other objects may stamp later. Everyday objects stay
on caps 1–5 and never pay the extension.

```{raw} html
<div class="caps-shapes">
  <div class="caps-shape">
    <div class="caps-shape__name">value</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">header.type</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload</span>
        <span class="caps-shape__swap">↔</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash</span>
      </div>
    </div>
    <template class="caps-shape__wire">
      <div class="caps-bytes">
        <div class="caps-bytes__seg caps-bytes__seg--gate">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>05</b><i>0000 0101</i></span></div>
          <div class="caps-bytes__cap">gate · bit2 → caps 1</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c1">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>51</b><i>0101 0001</i></span></div>
          <div class="caps-bytes__cap">caps 1 · face + payload.short + trash.short</div>
        </div>
        <div class="caps-bytes__seg fam--type">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--word"><b>face</b><i>id 23</i></span></div>
          <div class="caps-bytes__cap">← bit0 header.type.face</div>
        </div>
        <div class="caps-bytes__seg fam--payload">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>03</b></span></div>
          <div class="caps-bytes__cap">← bit4 body.payload.short</div>
        </div>
        <div class="caps-bytes__seg fam--trash">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>00</b></span></div>
          <div class="caps-bytes__cap">← bit6 body.trash.short</div>
        </div>
        <div class="caps-bytes__seg fam--payload">
          <div class="caps-bytes__cells">
            <span class="caps-bytes__cell"><b>72</b><i>r</i></span>
            <span class="caps-bytes__cell"><b>78</b><i>x</i></span>
            <span class="caps-bytes__cell"><b>66</b><i>f</i></span>
          </div>
          <div class="caps-bytes__cap">payload</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--pad">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>00</b></span></div>
          <div class="caps-bytes__cap">pad ×8</div>
        </div>
      </div>
    </template>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">item</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">header.type</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload</span>
        <span class="caps-shape__swap">↔</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--item">tree.item</span>
        <span class="caps-shape__tag caps-shape__tag--link">tree.link</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">module</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">header.type</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--bag">tree.bag</span>
        <span class="caps-shape__tag caps-shape__tag--item">tree.item</span>
        <span class="caps-shape__tag caps-shape__tag--link">tree.link</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--hub">version.hub</span>
        <span class="caps-shape__tag caps-shape__tag--current caps-shape__tag--opt">version.current</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">type</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">header.type</span>
        <span class="caps-shape__tag caps-shape__tag--reserve caps-shape__tag--opt">header.reserve</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--bag caps-shape__tag--opt">tree.bag</span>
        <span class="caps-shape__tag caps-shape__tag--item">tree.item</span>
        <span class="caps-shape__tag caps-shape__tag--link">tree.link</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--hub caps-shape__tag--opt">version.hub</span>
        <span class="caps-shape__tag caps-shape__tag--current caps-shape__tag--opt">version.current</span>
      </div>
      <span class="caps-shape__note">bases and field meta: TBD (no context)</span>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">field</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">header.type</span>
        <span class="caps-shape__tag caps-shape__tag--reserve caps-shape__tag--opt">header.reserve</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--item">tree.item</span>
        <span class="caps-shape__tag caps-shape__tag--link">tree.link</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">border</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">header.type</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--item">tree.item</span>
        <span class="caps-shape__tag caps-shape__tag--link">tree.link</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--6">
        <span class="caps-shape__byte-label">caps 6</span>
        <span class="caps-shape__tag caps-shape__tag--border">band.border</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">root</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">header.type</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload</span>
        <span class="caps-shape__swap">↔</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity</span>
        <span class="caps-shape__claim" title="body.payload is the id→offset pairs; no second use on this object">
          <span class="caps-shape__tag caps-shape__tag--index">alloc.index</span>
          <span class="caps-shape__claim-badge caps-shape__tag--payload">payload</span>
        </span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--bag">tree.bag</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--6">
        <span class="caps-shape__byte-label">caps 6</span>
        <span class="caps-shape__tag caps-shape__tag--border">band.border</span>
        <span class="caps-shape__tag caps-shape__tag--world">band.world</span>
        <span class="caps-shape__tag caps-shape__tag--magic">magic</span>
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
          <div class="caps-bytes__cap">caps 1 · face + payload.long</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c2">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>ff</b><i>…</i></span></div>
          <div class="caps-bytes__cap">caps 2 · identity + index</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c3">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>0c</b><i>…</i></span></div>
          <div class="caps-bytes__cap">caps 3 · bag.head + count</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c6">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>ff</b><i>…</i></span></div>
          <div class="caps-bytes__cap">caps 6 · border + world + magic</div>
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
        <span class="caps-shape__tag caps-shape__tag--type">header.type</span>
        <span class="caps-shape__tag caps-shape__tag--payload">body.payload</span>
        <span class="caps-shape__swap">↔</span>
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">alloc.identity</span>
        <span class="caps-shape__claim" title="body.payload is the id→offset pairs; no second use on this object">
          <span class="caps-shape__tag caps-shape__tag--index">alloc.index</span>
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
          <div class="caps-bytes__cap">caps 1 · face + payload.long</div>
        </div>
        <div class="caps-bytes__seg caps-bytes__seg--c2">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell"><b>f1</b><i>1111 0001</i></span></div>
          <div class="caps-bytes__cap">caps 2 · me + index.*</div>
        </div>
        <div class="caps-bytes__seg fam--type">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--word"><b>face</b><i>«index»</i></span></div>
          <div class="caps-bytes__cap">← bit0 type.face</div>
        </div>
        <div class="caps-bytes__seg fam--payload">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--word"><b>len</b><i>16×size</i></span></div>
          <div class="caps-bytes__cap">← bit5 payload.long</div>
        </div>
        <div class="caps-bytes__seg fam--identity">
          <div class="caps-bytes__cells"><span class="caps-bytes__cell caps-bytes__cell--word"><b>me</b></span></div>
          <div class="caps-bytes__cap">← bit0 identity.me</div>
        </div>
        <div class="caps-bytes__seg fam--index">
          <div class="caps-bytes__cells">
            <span class="caps-bytes__cell caps-bytes__cell--word"><b>size</b></span>
            <span class="caps-bytes__cell caps-bytes__cell--word"><b>count</b></span>
            <span class="caps-bytes__cell caps-bytes__cell--word"><b>prev</b></span>
            <span class="caps-bytes__cell caps-bytes__cell--word"><b>next</b></span>
          </div>
          <div class="caps-bytes__cap">← bits 4–7 alloc.index · claims payload</div>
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
        <span class="caps-shape__tag caps-shape__tag--trash">body.trash</span>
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
          <div class="caps-bytes__cap">caps 1 · trash.short only</div>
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
