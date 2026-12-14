# Object

An object is a run of bytes that says what it is before a reader knows its
kind. There is no struct per type and no schema beside the band: byte 0 says
which caps bytes exist, and every set caps bit switches one field on. From
those bits alone a reader finds the size of the object and the place of each
field.

## Parts

```
┌────────┬──────────────┬─────────┬───────┬─────────┬──────┬───────┐
│ header │ small fields │ reserve │ words │ payload │ name │ trash │
└────────┴──────────────┴─────────┴───────┴─────────┴──────┴───────┘
 └──────────── prefix ────────────┘
```

| part | what it is | switched by |
|---|---|---|
| header | gate, extension, caps bytes, extension caps bytes ({doc}`header`) | — |
| small fields | type.face / type.impl (8 bytes each when set), reserve / payload / trash / name lengths (1 or 8 bytes) | their caps bits |
| reserve | as many spare prefix bytes as the reserve length says | `reserve.short` / `reserve.long` |
| words | 8 bytes for every set word bit | the word bits |
| payload | as many bytes as the payload length says (`body[object]`) | `body.payload.short` / `body.payload.long` |
| name | as many bytes as the name length says | `identity.name_len` |
| trash | as many bytes as the trash length says (`body[object]`) | `body.trash.short` / `body.trash.long` |

Header, small fields and reserve together are the prefix. When words follow,
the prefix is padded to a multiple of 8, so the words lie on 8-byte
boundaries. There is no context part.
An object starts on an 8-byte boundary and its size is a multiple of 8:
whatever the parts do not fill is padding at the end.

The place of a word is the end of the padded prefix plus 8 bytes for every
set word bit before it, in bit order: caps byte 1 first, lowest bit first. A
clear bit, or a caps byte that does not exist, adds nothing.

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
