# Type system

Every live object may name what it is and which Impl applies. That is not a
struct beside the band: it is other objects in the same band — a **Face**
(catalog holder) and one or more **Impls** (editions).

```
instance                         Face (holder)              Impl (edition)
────────                         ─────────────              ──────────────
type.face ─────────────────────► «module»
type.impl ─────────────────────► Impl@V3  (pinned at create)
                                      ▲
Face.current.impl ─────────────────────┘  default for *new* creates only
```

| | Face | Impl |
|---|---|---|
| role | stable name and edition line | one edition (bases, fields, layout) |
| layout? | **no** — holder only | **yes** — how to read the instance |
| caps | {doc}`../caps/version` `hub.*` | `rev.*`, `bind.face` |
| id | stays when editions change | new object per edition |

Caps that carry the wires:

| caps | fields | meaning |
|---|---|---|
| 1 — {doc}`../caps/type` | `type.face`, `type.impl` | catalog id / pinned edition |
| 4 — {doc}`../caps/version` | `version` hub / rev / current / bind | Face line and Impl ring |

## Create

- **Usual:** write `type.face` **and** `type.impl`. At create, `type.impl`
  is typically the Face’s `current.impl`. The instance keeps that Impl id:
  later moves of `current.impl` do **not** reinterpret its bytes.
- **Face only** (`type.face`, no `type.impl`): identity / `isinstance` only.
  Not safe for objects whose payload or words depend on an Impl layout —
  a new live Impl would make old bytes unreadable. Do not store layout-
  bearing instances this way.
- **Impl only** (`type.impl`, no Face): Face via `bind.face` on the Impl;
  unusual.

`current.impl` may lag the ring tip while a new Impl is prepared. That lag
is for **creates and readers that opt into live**, not for rewriting
history of pinned instances.

## Pages

```{toctree}
:maxdepth: 1

face
impl
sample
```
