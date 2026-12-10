# Bit map

Every bit of caps 1 to 5 and what it adds. A word is 8 bytes; *prefix*,
*words*, *context* and *end* are the parts of the object as laid out on
{doc}`../index`.

| byte | bit | field | adds | where |
|---|---|---|---|---|
| 1 | 0 | `type.short` | 1-byte type id | prefix |
| 1 | 1 | `type.long` | 8-byte type id | prefix |
| 1 | 2 | `payload.short` | 1-byte length, then that many payload bytes | prefix, end |
| 1 | 3 | `payload.long` | 8-byte length, then that many payload bytes | prefix, end |
| 1 | 4 | `trash.short` | 1-byte length, then that many trash bytes | prefix, end |
| 1 | 5 | `trash.long` | 8-byte length, then that many trash bytes | prefix, end |
| 1 | 6 | `meta.magic` | a word | words |
| 1 | 7 | `meta.context` | 1-byte count, then that many words | prefix, context |
| 2 | 0 | `alloc.weight` | 1 byte, the weight class | prefix |
| 2 | 1 | `alloc.span` | a word | words |
| 2 | 2 | `alloc.prev` | a word | words |
| 2 | 3 | `alloc.next` | a word | words |
| 2 | 4 | `alloc.reserve` | a word | words |
| 2 | 5 | free | | |
| 2 | 6 | `acl.allow` | a word | words |
| 2 | 7 | `acl.deny` | a word | words |
| 3 | 0 | `identity.me` | a word | words |
| 3 | 1 | `identity.prev` | a word | words |
| 3 | 2 | `identity.next` | a word | words |
| 3 | 3 | `identity.name_len` | 1-byte length, then that many name bytes | prefix, end |
| 3 | 4 | `version.current` | a word | words |
| 3 | 5 | `version.back` | a word | words |
| 3 | 6 | `version.prev` | a word | words |
| 3 | 7 | `version.next` | a word | words |
| 4 | 0 | `ring.parent` | a word | words |
| 4 | 1 | `ring.prev` | a word | words |
| 4 | 2 | `ring.next` | a word | words |
| 4 | 3 | free | | |
| 4 | 4 | `hold.head` | a word | words |
| 4 | 5 | `hold.count` | a word | words |
| 4 | 6 | free | | |
| 4 | 7 | free | | |
| 5 | 0–7 | free | | |

`short` and `long` bits come in pairs: neither set means the field is off,
exactly one means a 1-byte or an 8-byte length or id, both set is undefined
and refused. A free bit must be 0. Bits of caps 6 and up are not named yet.
