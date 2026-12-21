# Object

An object is a run of bytes that says what it is before a reader knows its
kind. There is no struct per type and no schema beside the band: byte 0 says
which caps bytes exist, and every set caps bit switches one field on. From
those bits a reader finds the fixed words. `inherit.bases.count` then adds
the Face+Impl pairs ({doc}`caps/inherit`).

## Parts

```
┌────────┬──────────────┬─────────┬───────┬─────────┬──────┬───────┐
│ header │ small fields │ reserve │ words │ payload │ name │ trash │
└────────┴──────────────┴─────────┴───────┴─────────┴──────┴───────┘
 └──────────── prefix ────────────┘         ▲
                               header.size: gate to payload
```

| part | what it is | switched by |
|---|---|---|
| header | gate, extension, caps bytes, extension caps bytes ({doc}`header`) | — |
| small fields | type.face / type.impl (8 bytes each when set), size / payload / trash / name lengths (1 or 8 bytes) | their caps bits |
| reserve | spare prefix bytes; the count is `size` minus occupied | `size.short` / `size.long` |
| words | 8 bytes for every set word bit; `inherit.bases.count` then that many Face+Impl pairs after the last word | the word bits |
| payload | as many bytes as the payload length says (`body`) | `body.payload.short` / `body.payload.long` |
| name | as many bytes as the name length says | `identity.name_len` |
| trash | as many bytes as the trash length says (`body`) | `body.trash.short` / `body.trash.long` |

Header, small fields and reserve together are the prefix. When words follow,
the prefix is padded to a multiple of 8, so the words lie on 8-byte
boundaries. There is no context part.
`header.size` is the length from the gate to the payload ({doc}`caps/size`).
A reader that wants the payload adds that length and is there. The reserve
is `size` minus occupied. Without a size field the same length follows from
the caps, and the reserve is 0.
An object starts on an 8-byte boundary and its size is a multiple of 8:
whatever the parts do not fill is padding at the end.

The place of a word is the end of the padded prefix plus 8 bytes for every
set word bit before it, in bit order: caps byte 1 first, lowest bit first. A
clear bit, or a caps byte that does not exist, adds nothing. When
`inherit.bases.count` is set, its N Face+Impl pairs follow the last word:
16 bytes per pair. Those pairs are produced by the count; they are not
caps bits of their own.

Which bit switches which field is the {doc}`caps/index`. Four of the families
do not hold data but address objects: where one stands, which one it is, and
where it hangs. They are {doc}`addressing/index`.

What an object *is* — Face holders and Impl schemas — is the
{doc}`types/index`.

```{toctree}
:hidden:

header
caps/index
addressing/index
types/index
```
