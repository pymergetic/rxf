# Version

Bits 4–7 of caps byte 3: `current`, `back`, `prev`, `next`. A holder that
has a ring carries `current`: writers make it odd while they change the ring
and even after; a reader that sees odd, or a change, reads again.

Shares the byte with {doc}`identity`.
