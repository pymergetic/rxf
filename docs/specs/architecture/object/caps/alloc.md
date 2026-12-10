# Alloc

Bits 0–4 of caps byte 2: `weight` (one byte of the prefix — the weight
class), `span`, `prev`, `next` (words along the band), and `reserve` (word).
Bit 5 is free; {doc}`acl` sits on bits 6–7.

Magic and context live on caps byte 1 (bits 6–7), next to type / payload /
trash.
