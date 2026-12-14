# Face

A Face is a **holder** for schemas. It has a stable id and a name. It does
**not** carry a schema: no field layout, no bases in the Face itself. Schema
lives only on {doc}`impl` objects. The Face points at them through
{doc}`../caps/version` `hub.*`.

```
Face «module»
  identity / name
  hub.head     → oldest Impl   (newest = head → rev.prev)
  hub.current  → live Impl     (may lag the tip until you move it)
  hub.count    → how many Impls
```

## What a Face is for

- **Stable identity** — instances keep `type.face` across schema changes.
- **Catalog entry** — dotted names and `isinstance` use the Face id.
- **Edition line** — `hub` is the bag-like end of `version[face]`, parallel to
  `tree.bag`. The rev ring closes; newest needs no extra hub word.

## What a Face is not

- Not a schema. Resolving “layout of this Face object” as if it were an
  instance is wrong: the Face has no Impl of its own for that purpose.
- Not replaced when schema changes. A new Impl is inserted before head on
  the rev ring (and often lands at the growing end of the band);
  `hub.current` moves when you want the live tip to follow.

## Caps on a Face

Typical Face: {doc}`../caps/type` may name a meta Face (bootstrap), plus
`version.hub.*`. It does not need `rev` or `bind` — those sit on Impls.

See {doc}`sample` for a small closed set of Faces and Impls.
