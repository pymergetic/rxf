# Impl

An Impl is one **edition**: bases, field meta, layout — whatever “the type
says” for that generation. New edition = new Impl object. Old Impls stay so
pinned instances keep reading their bytes.

```
Impl
  rev.prev / rev.next              (ring under the Face)
  bind.face                        → Face
  payload / words                  (the edition itself)
```

## What an Impl is for

- **Frozen layout** for instances that wrote this id into `type.impl`.
- **Edition history** — walk the rev ring; tip = `hub.head → rev.prev`.
- **Bind** — `bind.face` recovers the Face when an instance holds only
  `type.impl`.

## Caps on an Impl

`version.rev.*` and `version.bind.face`. `type.face` on the Impl object
itself is usually the meta Face «type» (or bootstrap), not the Face this
edition belongs to — that is `bind.face`. See {doc}`../caps/version` and
{doc}`index`.

The Face holds `hub.*`. Walk from `hub.head` along `rev.next`; the tip is
`hub.head → rev.prev`. Live default for *new* creates is `current.impl`
(often that tip). Existing instances keep their pin.

See {doc}`sample`.
