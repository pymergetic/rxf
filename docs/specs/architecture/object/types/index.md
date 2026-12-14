# Type system

Every live object may name what it is and which schema applies. That is not a
struct beside the band: it is other objects in the same band — a **Face**
(catalog holder) and one or more **Impls** (schema generations).

```
instance                         Face (holder)              Impl (schema)
────────                         ─────────────              ─────────────
type.face ─────────────────────► «module»                   bases, layout, …
type.impl ────────────┐            │ hub.current
                      └──────────► Impl@V3 ◄────────────────┘
```

| | Face | Impl |
|---|---|---|
| role | stable name and edition line | one schema generation |
| schema? | **no** — holder only | **yes** — the schema |
| caps | {doc}`../caps/version` `hub.*` | `rev.*`, `bind.face` |
| id | stays when schema changes | new object per generation |

Caps that carry the wires:

| caps | fields | meaning |
|---|---|---|
| 1 — {doc}`../caps/type` | `type.face`, `type.impl` | what this object is / which schema it uses |
| 4 — {doc}`../caps/version` | `version[face]` hub / rev / bind | Face line and Impl ring |

## Create

- **No pin:** write `type.face` only. Schema = that Face’s `hub.current`.
- **Pin:** write `type.face` **and** `type.impl`. Face for identity
  (`isinstance`); Impl for the frozen schema.
- **Impl-only** on an instance (`type.impl` without Face) is possible via
  `bind.face` on the Impl, but not the default.

## Pages

```{toctree}
:maxdepth: 1

face
impl
sample
```
