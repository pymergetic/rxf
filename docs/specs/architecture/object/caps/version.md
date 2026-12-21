# Version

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
    <div class="caps-lane__label caps-lane__label--c4">caps 4</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--version caps-lane__group--focus caps-lane__group--span6">
        <div class="caps-lane__group-name">version</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__group caps-lane__group--face caps-lane__group--focus caps-lane__group--span3">
          <div class="caps-lane__group-name">face</div>
          <div class="caps-lane__group-ends">
            <div class="caps-lane__field">head</div>
            <div class="caps-lane__field">count</div>
            <div class="caps-lane__field">current</div>
          </div>
        </div>
        <div class="caps-lane__group caps-lane__group--impl caps-lane__group--span3">
          <div class="caps-lane__group-name">impl</div>
          <div class="caps-lane__group-ends">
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
</div>
```

Bits 0–5 of caps byte 4 — `version.face.*` on Faces, `version.impl.*` on
Impls. The second token is the carrier; the third is the word.

```
bit 0   version.face.head       word: id of the oldest Impl
bit 1   version.face.count      word: how many Impls the ring holds
bit 2   version.face.current    word: id of the live Impl (create default)
bit 3   version.impl.prev       word: previous Impl in the edition ring
bit 4   version.impl.next       word: next Impl in the edition ring
bit 5   version.impl.bind       word: id of the Face this Impl belongs to
```

Bits 6–7 are {doc}`hold`: `hold.inst.head` and `hold.inst.count`.
There is no `tail` word. Face bits are contiguous (0–2), then Impl bits
(3–5).

## Who carries which end

| path | on | like |
|---|---|---|
| `version.face.head` / `count` | Face | `tree.bag` — enter the line |
| `version.face.current` | Face | live tip — may lag the ring |
| `version.impl.prev` / `next` | Impl | `tree.item` — walk editions sideways |
| `version.impl.bind` | Impl | `tree.link` — way back to the Face |

A Face without editions yet may carry only `head` (0) and `count` (0) and
leave `current` off or zero. An Impl always needs `prev` / `next` to sit
in the ring; `bind` names which Face this edition belongs to (not the
Impl’s own `type.face`).

**Law:** Faces carry only `version.face.*`. Impls carry only
`version.impl.*`. Never the other way around.

## Ring: newest is one step back from head

Editions form a closed ring, ordered oldest → newest along `next`.
`head` is the oldest. Insert a new Impl immediately before head (classic
circular-list append): then the newest is always

```
newest = version.face.head → version.impl.prev
```

No separate word for “tail”. Walk a full history from `head` by `next`
until you return; peek the latest with one `prev` off head.

`version.face.current` is independent of that geometry. After a new Impl is
written (typically at the growing end of the band), you may leave `current`
on the previous live edition until the new one is ready, then move current
to it — often to that same newest. Until you move it, readers that follow
`current` still see the old live Impl; readers that look at
`head → prev` already see the candidate at the ring tip.

When current has caught up, `version.face.current == head → prev`.
When it lags, current sits somewhere earlier on the ring and newest is still
`head → prev`. Pinned instances ignore that move: they keep
`type.impl`.

## Sample rings

Same ids as {doc}`../types/sample`. A Face holds `version.face.*`. Each
Impl of that Face holds `version.impl.*` and binds back to the Face.

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">4</span>
      <span class="caps-obj__name">object</span>
      <span class="caps-obj__note">Face · version.face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--f">40</span></span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.count</span>
        <span class="caps-obj__value">2</span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.current</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--g">41</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">head →</div>
  <div class="caps-obj caps-obj--f">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--f">40</span>
      <span class="caps-obj__name">object@V1</span>
      <span class="caps-obj__note">oldest</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--g">41</span> newest</span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--g">41</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">next →</div>
  <div class="caps-obj caps-obj--g">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--g">41</span>
      <span class="caps-obj__name">object@V2</span>
      <span class="caps-obj__note">live</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--f">40</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--f">40</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span></span>
      </div>
    </div>
  </div>
</div>
<div class="caps-objs">
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">5</span>
      <span class="caps-obj__name">module</span>
      <span class="caps-obj__note">Face · version.face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">20</span></span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.count</span>
        <span class="caps-obj__value">3</span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.current</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">22</span></span>
      </div>
    </div>
  </div>
</div>
<div class="caps-objs">
  <div class="caps-obj caps-obj--d">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--d">20</span>
      <span class="caps-obj__name">module@V1</span>
      <span class="caps-obj__note">oldest</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">22</span> newest</span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--h">21</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">next →</div>
  <div class="caps-obj caps-obj--h">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--h">21</span>
      <span class="caps-obj__name">module@V2</span>
      <span class="caps-obj__note">older pin</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">20</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">22</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">next →</div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">22</span>
      <span class="caps-obj__name">module@V3</span>
      <span class="caps-obj__note">live</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--h">21</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">20</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span></span>
      </div>
    </div>
  </div>
</div>
<div class="caps-objs">
  <div class="caps-obj caps-obj--e">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--e">6</span>
      <span class="caps-obj__name">list</span>
      <span class="caps-obj__note">Face · version.face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.head</span>
        <span class="caps-obj__value"><span class="caps-id">24</span></span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.current</span>
        <span class="caps-obj__value"><span class="caps-id">24</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">head →</div>
  <div class="caps-obj">
    <div class="caps-obj__head">
      <span class="caps-id">24</span>
      <span class="caps-obj__name">list@V1</span>
      <span class="caps-obj__note">only edition</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.prev</span>
        <span class="caps-obj__value"><span class="caps-id">24</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.next</span>
        <span class="caps-obj__value"><span class="caps-id">24</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--e">6</span></span>
      </div>
    </div>
  </div>
</div>
```

Face «object»: ring `40 → 41 → 40`. `head` is 40, newest is `40`’s
`prev` = 41, `current` is 41. Face «module»: ring `20 → 21 → 22 → 20`.
`head` is 20, newest is `20`’s `prev` = 22, `current` is 22. Face
«list»: one Impl, ring `24 → 24`; `head` and `current` are both 24.

Create copies `version.face.current` into `type.impl` (with `type.face`).
`frozen_pkg` still pins `module@V2` (`21`); a later move of `current`
does not retarget it. The instance ring hangs off the Impl: holder on
{doc}`hold`, members on {doc}`ring`. See {doc}`../types/index`.

## Not a bag seqlock

Odd/even counters for lock-free walks of an **item** ring are not these
words. That belongs with {doc}`../addressing/bag`, not with Face/Impl
history.
