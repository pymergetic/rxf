# Impl

An Impl is one **edition**: field meta, layout — whatever “the type
says” for that generation. New edition = new Impl object. Old Impls stay so
pinned instances keep reading their bytes. The Impl is the only type
object that carries bases ({doc}`../caps/inherit`).

```
Impl
  version.impl.prev / next     (ring under the Face)
  version.impl.bind            → Face
  inherit.bases.count          → how many Impls this Impl points at;
                                 N Face+Impl pairs follow
  inherit.reverse.count        → how many Impls point at this Impl
  hold.inst.head / count       → instances pinned to this edition
  payload / words              (the edition itself)
```

## What an Impl is for

- **Frozen layout** for instances that wrote this id into `type.impl`.
- **Edition history** — walk the ring; tip = `head → prev`.
- **Bind** — `version.impl.bind` recovers the Face when an instance holds
  only `type.impl`.

## Caps on an Impl

An Impl always carries `inherit.bases.count` and
`inherit.reverse.count`, plus `version.impl.prev`,
`version.impl.next`, `version.impl.bind`, `hold.inst.head` and
`hold.inst.count`.
`type.face` on the Impl object itself walks to root «object». The Face
this edition belongs to is `version.impl.bind`. The Impl is that Face’s
layout. See {doc}`../caps/version` and {doc}`index`.

The Face holds `version.face.head` / `count`. Walk from `head` along
`next`; the tip is `head → prev`. Live default for *new* creates is
`version.face.current` (often that tip). Existing instances keep their pin.

Never carries `version.face.*` (`head`, `count`, `current`).
Never carries `ring.inst.*`: those sit on the instances.

A type Impl holds layout. A function Impl also holds the unit, the
headers and one binary per architecture ({doc}`../../code`).

See {doc}`sample`.
