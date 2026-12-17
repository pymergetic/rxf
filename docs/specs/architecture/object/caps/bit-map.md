# Bit map

Every bit of caps 1 to 5 and what it adds. A word is 8 bytes; *prefix*,
*words*, *reserve* and *end* are the parts of the object as laid out on
{doc}`../index`. A field has the colour of its family, as in {doc}`groups`.

| byte | bit | field | adds | where |
|---|---|---|---|---|
| 1 | 0 | <span class="caps-tag fam--type">type.face</span> | 8-byte Face id | prefix |
| 1 | 1 | <span class="caps-tag fam--type">type.impl</span> | 8-byte Impl id | prefix |
| 1 | 2 | <span class="caps-tag fam--reserve">reserve.short</span> | 1-byte length, then that many spare prefix bytes | prefix |
| 1 | 3 | <span class="caps-tag fam--reserve">reserve.long</span> | 8-byte length, then that many spare prefix bytes | prefix |
| 1 | 4 | <span class="caps-tag fam--payload">body.payload.short</span> | 1-byte length, then that many payload bytes | prefix, end |
| 1 | 5 | <span class="caps-tag fam--payload">body.payload.long</span> | 8-byte length, then that many payload bytes | prefix, end |
| 1 | 6 | <span class="caps-tag fam--trash">body.trash.short</span> | 1-byte length, then that many trash bytes | prefix, end |
| 1 | 7 | <span class="caps-tag fam--trash">body.trash.long</span> | 8-byte length, then that many trash bytes | prefix, end |
| 2 | 0 | <span class="caps-tag fam--identity">alloc.identity.me</span> | a word | words |
| 2 | 1 | <span class="caps-tag fam--identity">alloc.identity.prev</span> | a word | words |
| 2 | 2 | <span class="caps-tag fam--identity">alloc.identity.next</span> | a word | words |
| 2 | 3 | <span class="caps-tag fam--identity">alloc.identity.name_len</span> | 1-byte length, then that many name bytes | prefix, end |
| 2 | 4 | <span class="caps-tag fam--index">alloc.index.size</span> | a word | words |
| 2 | 5 | <span class="caps-tag fam--index">alloc.index.count</span> | a word | words |
| 2 | 6 | <span class="caps-tag fam--index">alloc.index.prev</span> | a word | words |
| 2 | 7 | <span class="caps-tag fam--index">alloc.index.next</span> | a word | words |
| 3 | 0 | <span class="caps-tag fam--acl">access.acl.allow</span> | a word | words |
| 3 | 1 | <span class="caps-tag fam--acl">access.acl.deny</span> | a word | words |
| 3 | 2 | <span class="caps-tag fam--bag">tree.bag.head</span> | a word | words |
| 3 | 3 | <span class="caps-tag fam--bag">tree.bag.count</span> | a word | words |
| 3 | 4 | <span class="caps-tag fam--item">tree.item.prev</span> | a word | words |
| 3 | 5 | <span class="caps-tag fam--item">tree.item.next</span> | a word | words |
| 3 | 6 | <span class="caps-tag fam--link">tree.link.parent</span> | a word | words |
| 3 | 7 | free | | |
| 4 | 0 | <span class="caps-tag fam--hub">version.hub.head</span> | a word | words |
| 4 | 1 | <span class="caps-tag fam--hub">version.hub.count</span> | a word | words |
| 4 | 2 | <span class="caps-tag fam--rev">version.rev.prev</span> | a word | words |
| 4 | 3 | <span class="caps-tag fam--rev">version.rev.next</span> | a word | words |
| 4 | 4 | <span class="caps-tag fam--current">version.current.impl</span> | a word | words |
| 4 | 5 | <span class="caps-tag fam--bind">version.bind.face</span> | a word | words |
| 4 | 6–7 | free | | |
| 5 | 0–7 | free | | |
| 6 | 0 | <span class="caps-tag fam--border">band.border.weight</span> | a word | words |
| 6 | 1 | <span class="caps-tag fam--border">band.border.reserve</span> | a word | words |
| 6 | 2 | <span class="caps-tag fam--world">band.world.offset</span> | a word | words |
| 6 | 3 | <span class="caps-tag fam--world">band.world.size</span> | a word | words |
| 6 | 4 | <span class="caps-tag fam--world">band.world.mint</span> | a word | words |
| 6 | 5 | <span class="caps-tag fam--world">band.world.density</span> | a word | words |
| 6 | 6 | <span class="caps-tag fam--world">band.world.end</span> | a word | words |
| 6 | 7 | <span class="caps-tag fam--magic">magic.value</span> | a word | words |
| 7 | 0–7 | free | | |
| 8 | 0–7 | free | | |
| 9 | 0–7 | free | | |
| 10 | 0–7 | free | | |

`type.face` and `type.impl` may both be set (Face and Impl ids in the
prefix). `short` and `long` bits (reserve, body lengths) come in pairs:
neither set means the field is off, exactly one means a 1-byte or an 8-byte
length, both set is undefined and refused. A free bit must be 0. Caps 6–10
need the first extension byte. Bits of caps 11 and up are not named yet.
