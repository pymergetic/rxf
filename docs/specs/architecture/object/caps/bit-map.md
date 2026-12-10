# Bit map

Every bit of caps 1 to 5 and what it adds. A word is 8 bytes; *prefix*,
*words*, *context* and *end* are the parts of the object as laid out on
{doc}`../index`. A field has the colour of its family, as in {doc}`groups`.

| byte | bit | field | adds | where |
|---|---|---|---|---|
| 1 | 0 | <span class="caps-tag fam--type">type.short</span> | 1-byte type id | prefix |
| 1 | 1 | <span class="caps-tag fam--type">type.long</span> | 8-byte type id | prefix |
| 1 | 2 | <span class="caps-tag fam--payload">payload.short</span> | 1-byte length, then that many payload bytes | prefix, end |
| 1 | 3 | <span class="caps-tag fam--payload">payload.long</span> | 8-byte length, then that many payload bytes | prefix, end |
| 1 | 4 | <span class="caps-tag fam--trash">trash.short</span> | 1-byte length, then that many trash bytes | prefix, end |
| 1 | 5 | <span class="caps-tag fam--trash">trash.long</span> | 8-byte length, then that many trash bytes | prefix, end |
| 1 | 6 | <span class="caps-tag fam--context">context.short</span> | 1-byte count, then that many words | prefix, context |
| 1 | 7 | <span class="caps-tag fam--context">context.long</span> | 8-byte count, then that many words | prefix, context |
| 2 | 0 | <span class="caps-tag fam--identity">identity.me</span> | a word | words |
| 2 | 1 | <span class="caps-tag fam--identity">identity.prev</span> | a word | words |
| 2 | 2 | <span class="caps-tag fam--identity">identity.next</span> | a word | words |
| 2 | 3 | <span class="caps-tag fam--identity">identity.name_len</span> | 1-byte length, then that many name bytes | prefix, end |
| 2 | 4 | <span class="caps-tag fam--version">version.current</span> | a word | words |
| 2 | 5 | <span class="caps-tag fam--version">version.back</span> | a word | words |
| 2 | 6 | <span class="caps-tag fam--version">version.prev</span> | a word | words |
| 2 | 7 | <span class="caps-tag fam--version">version.next</span> | a word | words |
| 3 | 0 | <span class="caps-tag fam--acl">acl.allow</span> | a word | words |
| 3 | 1 | <span class="caps-tag fam--acl">acl.deny</span> | a word | words |
| 3 | 2 | <span class="caps-tag fam--hold">hold.head</span> | a word | words |
| 3 | 3 | <span class="caps-tag fam--hold">hold.count</span> | a word | words |
| 3 | 4 | <span class="caps-tag fam--ring">ring.parent</span> | a word | words |
| 3 | 5 | <span class="caps-tag fam--ring">ring.prev</span> | a word | words |
| 3 | 6 | <span class="caps-tag fam--ring">ring.next</span> | a word | words |
| 3 | 7 | <span class="caps-tag fam--magic">magic.value</span> | a word | words |
| 4 | 0 | <span class="caps-tag fam--alloc">alloc.size</span> | a word | words |
| 4 | 1 | <span class="caps-tag fam--alloc">alloc.count</span> | a word | words |
| 4 | 2 | <span class="caps-tag fam--alloc">alloc.prev</span> | a word | words |
| 4 | 3 | <span class="caps-tag fam--alloc">alloc.next</span> | a word | words |
| 4 | 4 | <span class="caps-tag fam--arena">arena.offset</span> | a word | words |
| 4 | 5 | <span class="caps-tag fam--arena">arena.size</span> | a word | words |
| 4 | 6 | <span class="caps-tag fam--border">border.reserve</span> | a word | words |
| 4 | 7 | free | | |
| 5 | 0–7 | free | | |

`short` and `long` bits come in pairs: neither set means the field is off,
exactly one means a 1-byte or an 8-byte length or id, both set is undefined
and refused. A free bit must be 0. Bits of caps 6 and up are not named yet.
