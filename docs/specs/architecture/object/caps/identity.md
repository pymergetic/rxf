# Identity

Bits 0–3 of caps byte 3: `me`, `prev`, `next` (words — the circle of ids),
and `name_len` (one byte in the prefix; name bytes at the end of the object).
No name costs nothing. A name has no dot (paths use dots between names).

Shares the byte with {doc}`version`.
