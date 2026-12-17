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
        <div class="caps-lane__fam caps-lane__fam--hub caps-lane__fam--focus caps-lane__fam--span2">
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
</div>
```

Bits 0–5 of caps byte 4 — the group `version`, parallel to
`tree`: a Face holds the line of editions; each Impl is a member of
that ring.

```
bit 0   hub.head       word: id of the oldest Impl (entry for a full walk)
bit 1   hub.count      word: how many Impls the rev ring holds
bit 2   rev.prev       word: previous Impl in the edition ring
bit 3   rev.next       word: next Impl in the edition ring
bit 4   current.impl    word: id of the live Impl (own end, before bind)
bit 5   bind.face      word: id of the Face this Impl belongs to
```

Bits 6–7 are free. There is no `tail` word. `hub` is only `head` /
`count`, like `tree.bag`; `current.impl` sits alone before `bind`, so the
edition geometry (hub → rev → bind) stays parallel to tree and the live
pointer is a separate switch.

## Who carries which end

| end | on | like |
|---|---|---|
| `hub` | Face | `tree.bag` — enter the line downward (`head`, `count`) |
| `rev` | Impl | `tree.item` — walk editions sideways |
| `current.impl` | Face | live tip — may lag the ring; bit before `bind` |
| `bind` | Impl | `tree.link` — way back to the Face |

A Face without editions yet may carry only `hub` (count 0, head 0) and
leave `current.impl` off or zero. An Impl always needs `rev` to sit in the
ring; `bind.face` names which Face this edition belongs to (not the Impl’s
own `type.face`).

## Rev ring: newest is one step back from head

Editions form a closed ring, ordered oldest → newest along `rev.next`.
`hub.head` is the oldest. Insert a new Impl immediately before head (classic
circular-list append): then the newest is always

```
newest = hub.head → rev.prev
```

No separate hub word for “tail”. Walk a full history from `hub.head` by
`rev.next` until you return; peek the latest with one `rev.prev` off head.

`current.impl` is independent of that geometry. After a new Impl is written
(typically at the growing end of the band), you may leave `current.impl` on
the previous live edition until the new one is ready, then move current to
it — often to that same newest. Until you move it, readers that follow
`current.impl` still see the old live Impl; readers that look at
`head → rev.prev` already see the candidate at the ring tip.

When current has caught up, `current.impl == hub.head → rev.prev`. When it
lags, current sits somewhere earlier on the ring and newest is still
`head → rev.prev`. Pinned instances ignore that move: they keep
`type.impl`.

## Face and Impls

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">5</span>
      <span class="caps-obj__name">module</span>
      <span class="caps-obj__note">Face (hub)</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--hub">
        <span class="caps-obj__field">hub.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">20</span></span>
      </div>
      <div class="caps-obj__row fam--hub">
        <span class="caps-obj__field">hub.count</span>
        <span class="caps-obj__value">3</span>
      </div>
      <div class="caps-obj__row fam--current">
        <span class="caps-obj__field">current.impl</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">22</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">→</div>
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">20</span>
      <span class="caps-obj__name">impl@V1</span>
      <span class="caps-obj__note">head = oldest</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--rev">
        <span class="caps-obj__field">rev.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">22</span> newest</span>
      </div>
      <div class="caps-obj__row fam--rev">
        <span class="caps-obj__field">rev.next</span>
        <span class="caps-obj__value"><span class="caps-id">21</span></span>
      </div>
      <div class="caps-obj__row fam--bind">
        <span class="caps-obj__field">bind.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">5</span></span>
      </div>
    </div>
  </div>
</div>
```

Ring walk: `20 → 21 → 22 → 20`. Face `5` keeps `hub.head` = 20 (oldest).
Newest is one step back: `20.rev.prev` = 22. Here `current.impl` already
equals that tip. Create copies that id into `type.impl` (with `type.face`);
later `current.impl` changes do not retarget existing instances.

Instance rings that hang off an Impl are not on caps 4 yet. See
{doc}`../types/index`.

## Not a bag seqlock

Odd/even counters for lock-free walks of an **item** ring are not these
words. That belongs with {doc}`../addressing/bag`, not with Face/Impl
history.
