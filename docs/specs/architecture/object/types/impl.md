# Impl

An Impl is one **schema generation**: bases, field meta, layout — whatever
“the type says” for that edition. New schema version = new Impl object. Old
Impls stay addressable while anything still pins them.

```
Impl module@V3
  type.face   → meta Face «type»   (or bootstrap rule; not the held Face)
  bind.face   → Face «module»      (which Face this edition belongs to)
  rev.prev / rev.next              (edition ring)
  payload / words                  (the schema itself)
```

## Bind is not type

`type.face` on an Impl is **not** the Face it editions. That Face is
`bind.face`. The Impl’s own `type.face` is only “what kind of object is this
Impl” in the meta sense (bootstrap). Conflating the two makes `isinstance`
and schema resolve lie.

## Caps on an Impl

| end | words | role |
|---|---|---|
| `rev` | prev, next | sit in the Face’s edition ring (like `tree.item`) |
| `bind` | face | return to the Face (like `tree.link.parent`) |

The Face holds `hub.*`. Walk from `hub.head` along `rev.next`; the tip is
`hub.head → rev.prev`. Live schema is `hub.current` (often that tip).

## Instances

An instance that pins writes `type.impl` to this Impl’s id and keeps
`type.face` on the Face for identity. Schema bytes are read from the Impl;
the Face is never asked for a layout.

See {doc}`sample`.
