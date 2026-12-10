# Ring

Bits 0–2 of caps byte 4: `parent`, `prev`, `next` — each a word (an id). An
object in a parent's ring carries all three. The ring holds ids, never
positions. Bit 3 is free; {doc}`hold` follows on bits 4–5.
