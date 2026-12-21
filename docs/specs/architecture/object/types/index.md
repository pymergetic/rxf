# Type system

Every live object may name what it is and which Impl applies. That is not a
struct beside the band: it is other objects in the same band — a **Face**
(catalog holder) and one or more **Impls** (editions).

The type of an instance is its Face: `pymergetic` is a `module`.
Face «object» is the root of the catalog chain.

```
instance                         Face (holder)              Impl (edition)
────────                         ─────────────              ──────────────
type.face ─────────────────────► «module»
type.impl ─────────────────────► Impl@V3  (pinned at create)
                                      ▲
version.face.current ─────────────────┘  default for *new* creates only
```

| | Face | Impl |
|---|---|---|
| role | stable name and edition line | one edition (fields, layout) |
| layout? | **no** — holder only | **yes** — how to read the instance |
| caps | `version.face.head`, `count`, `current` | `version.impl.prev`, `next`, `bind` |
| inherit | — | `inherit.bases.count`, `inherit.reverse.count` |
| hold / ring | — | `hold.inst.head`, `hold.inst.count` on the Impl; `ring.inst.*` on the instance |
| id | stays when editions change | new object per edition |

Caps that carry the wires:

| caps | fields | meaning |
|---|---|---|
| 1 — {doc}`../caps/type` | `type.face`, `type.impl` | catalog id / pinned edition |
| 3 — {doc}`../caps/inherit` | `inherit.bases.count`, `inherit.reverse.count` | bases count produces Face+Impl pairs; reverse is a count |
| 4 — {doc}`../caps/version` | `version.face.*` / `version.impl.*` | Face line and Impl ring |
| 4 — {doc}`../caps/hold` | `hold.inst.head`, `hold.inst.count` | Impl holder of instances of this edition |
| 5 — {doc}`../caps/ring` | `ring.inst.prev`, `next` | instance ring of one Impl |

## Create

- **Usual:** write `type.face` **and** `type.impl`. At create, `type.impl`
  is typically the Face’s `version.face.current`. The instance keeps that
  Impl id: later moves of `current` do **not** reinterpret its bytes.
- **Face only** (`type.face`, no `type.impl`): identity / `isinstance` only.
  Not safe for objects whose payload or words depend on an Impl layout —
  a new live Impl would make old bytes unreadable. Do not store layout-
  bearing instances this way.
- **Impl only** (`type.impl`, no Face): Face via `version.impl.bind` on the
  Impl; unusual.

`version.face.current` may lag the ring tip while a new Impl is prepared.
That lag is for **creates and readers that opt into live**, not for
rewriting history of pinned instances.

## Who carries what

Caps 1 is the pointer: `type.face` names the actual type, `type.impl` pins
that type’s layout. Caps 3 sits on Impls only: both inherit counters.
A Face carries no inherit bit. Caps 4 is the role:
`version.face.*` on a Face, `version.impl.*` and `hold.inst.*` on an Impl.
Caps 5 is `ring.inst.*` on the instance. «object» is the
root Face: versioned like every Face, and still not the type of
`pymergetic`. Same ids as {doc}`sample`.

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--d">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--d">1</span>
      <span class="caps-obj__name">pymergetic</span>
      <span class="caps-obj__note">instance · type module</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span> module</span>
      </div>
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.impl</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">22</span> V3</span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.inst.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">1</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.inst.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">1</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">5</span>
      <span class="caps-obj__name">module</span>
      <span class="caps-obj__note">Face · version.face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span> object</span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.head</span>
        <span class="caps-obj__value"><span class="caps-id">20</span></span>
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
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">22</span>
      <span class="caps-obj__name">module@V3</span>
      <span class="caps-obj__note">Impl · version.impl</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span> object</span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span> module</span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__pairs">
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 0</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--a">4</span><span class="caps-id caps-id--f">40</span></span>
        </div>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">1</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.count</span>
        <span class="caps-obj__value">1</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">4</span>
      <span class="caps-obj__name">object</span>
      <span class="caps-obj__note">root Face · version.face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type caps-obj__row--dim">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value">—</span>
      </div>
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
  <div class="caps-obj caps-obj--f">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--f">40</span>
      <span class="caps-obj__name">object@V1</span>
      <span class="caps-obj__note">Impl, older</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span> object</span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">2</span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.count</span>
        <span class="caps-obj__value">0</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--g">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--g">41</span>
      <span class="caps-obj__name">object@V2</span>
      <span class="caps-obj__note">Impl, live</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span> object</span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">2</span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.count</span>
        <span class="caps-obj__value">0</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--e">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--e">6</span>
      <span class="caps-obj__name">list</span>
      <span class="caps-obj__note">Face · version.face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span> object</span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.current</span>
        <span class="caps-obj__value"><span class="caps-id">24</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj">
    <div class="caps-obj__head">
      <span class="caps-id">24</span>
      <span class="caps-obj__name">list@V1</span>
      <span class="caps-obj__note">Impl · inherits V2</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--e">6</span> list</span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__pairs">
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 0</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--a">4</span><span class="caps-id caps-id--g">41</span></span>
        </div>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.count</span>
        <span class="caps-obj__value">0</span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--h">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--h">9</span>
      <span class="caps-obj__name">mapping</span>
      <span class="caps-obj__note">Face · version.face</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span> object</span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.current</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--h">25</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--h">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--h">25</span>
      <span class="caps-obj__name">mapping@V1</span>
      <span class="caps-obj__note">Impl · two bases</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--h">9</span> mapping</span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">2</span>
      </div>
      <div class="caps-obj__pairs">
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 0</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--a">4</span><span class="caps-id caps-id--g">41</span></span>
        </div>
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 1</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--e">6</span><span class="caps-id">24</span></span>
        </div>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.count</span>
        <span class="caps-obj__value">0</span>
      </div>
    </div>
  </div>
</div>
```

Read left to right:

1. `pymergetic` is a `module`. It points at Face `5` and pins Impl `22`.
2. Face `module` is the type. It is versioned. `type.face` = 4 walks to
   the root «object».
3. Impl `module@V3` is an edition of `module`. `version.impl.bind` = 5.
   `type.face` = 4 is the same root walk.
4. Face `object` is the root. It carries `version.face.*` and live Impl
   `41` «object@V2». Pins stay on the actual type: `pymergetic` keeps `22`.
5. Impl `object@V1` is the older edition. The pair on `module@V3` still names
   Face `4` and Impl `40`. Reverse on `40` is 4: `module@V1`, `module@V2`,
   `module@V3` and `string@V1` point at it.
6. Impl `object@V2` is live. `list@V1` inherited after `current` moved,
   so its pair names Face `4` and Impl `41`. `mapping@V1` has two
   bases: `(4, 41)` and `(6, 24)`. Reverse on `41` is 2.

A Face carries `version.face.*` and no inherit bit. An Impl
carries both inherit counters, `version.impl.*` and `hold.inst.*`.
An instance carries `ring.inst.*`.
Pins name the Impl of the actual type (`module@V3`).
Shapes: `value`, `item`, `field` are instances; `module` and `object`
are Faces; `impl` is an Impl.

## Pages

```{toctree}
:maxdepth: 1

face
impl
sample
```
