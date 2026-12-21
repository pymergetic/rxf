# Face

A Face is a **holder** for Impl editions. It has a stable id and a name. It
does **not** carry layout: no field list on the Face itself.
Layout lives only on {doc}`impl` objects. The Face points at them through
{doc}`../caps/version` `version.face.*`. The Face carries no inherit
counter: bases and reverse sit on the Impl. Only an edition knows what
it calls — an Impl always points at an Impl.

```
Face «module»
  identity / name
  version.face.head       → oldest Impl   (newest = head → prev)
  version.face.count      → how many Impls
  version.face.current    → live Impl     (may lag the tip)
```

## What a Face is for

- **Stable identity** — instances keep `type.face` across edition changes.
- **Catalog entry** — dotted names and `isinstance` use the Face id.
- **Edition line** — `version.face.head` / `count` are the bag-like end,
  parallel to `tree.bag`. The ring closes; newest needs no extra word.
- **Create default** — new instances usually pin `type.impl` =
  `version.face.current` at create time.

## What a Face is not

- Not an Impl. Resolving “layout of this Face object” as if it were an
  instance is wrong: the Face has no Impl of its own for that purpose.
- Not replaced when layout changes. A new Impl is inserted before head on
  the ring (and often lands at the growing end of the band);
  `version.face.current` moves when you want new creates to follow.
- Never carries `version.impl.*` (`prev`, `next`, `bind`).
- Never carries `hold.inst.*` or `ring.inst.*`. The Impl holds instances.
- Never carries `inherit.bases.count`, `inherit.reverse.count` or a
  pair list. Those sit on Impls.

## Caps on a Face

A Face carries no inherit bit at all. Typical Face:
{doc}`../caps/type` `type.face` walks to root «object», plus
`version.face.head`, `version.face.count`, and usually
`version.face.current`. Layout pins live on instances of this Face.
Bases live on the Impls of this Face.
`version.impl.*` and `hold.inst.*` sit on Impls. `ring.inst.*` sit on
instances. Face «object» is a Face too: it carries
`version.face.*`. It has no `type.*` of its own.

See {doc}`sample` for a small closed set of Faces and Impls.
