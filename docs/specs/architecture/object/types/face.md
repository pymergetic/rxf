# Face

A Face is a **holder** for Impl editions. It has a stable id and a name. It
does **not** carry layout: no field list, no bases in the Face itself.
Layout lives only on {doc}`impl` objects. The Face points at them through
{doc}`../caps/version` `hub.*`.

```
Face «module»
  identity / name
  hub.head     → oldest Impl   (newest = head → rev.prev)
  hub.count    → how many Impls
  current.impl  → live Impl     (own bit before bind; may lag the tip)
```

## What a Face is for

- **Stable identity** — instances keep `type.face` across edition changes.
- **Catalog entry** — dotted names and `isinstance` use the Face id.
- **Edition line** — `hub` is the bag-like end of `version`, parallel to
  `tree.bag`. The rev ring closes; newest needs no extra hub word.
- **Create default** — new instances usually pin `type.impl` =
  `current.impl` at create time.

## What a Face is not

- Not an Impl. Resolving “layout of this Face object” as if it were an
  instance is wrong: the Face has no Impl of its own for that purpose.
- Not replaced when layout changes. A new Impl is inserted before head on
  the rev ring (and often lands at the growing end of the band);
  `current.impl` moves when you want new creates to follow.

## Caps on a Face

Typical Face: {doc}`../caps/type` may name a meta Face (bootstrap), plus
`version.hub.*` and usually `current.impl`. It does not need `rev` or
`bind` — those sit on Impls.

See {doc}`sample` for a small closed set of Faces and Impls.
