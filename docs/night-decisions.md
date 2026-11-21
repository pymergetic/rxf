# Night decisions

Decisions taken during the unattended run on the branch `night`, where a question was open and no one was
there to answer it. Each entry says what was chosen, why, and what the alternative was. Confirm an entry, or
overturn it and the code that follows it. Nothing here is binding until it is moved into the specification.

## Topic E: open questions of the arena page

### Does a schema inherit

**Chosen:** no. The fields of a type describe its direct instances only.

**Why:** an inheriting schema needs rules the design has not said: the order of the base fields and the own
fields in one context, what happens when two fields claim the same position, and what the release check does
for a base that is itself reachable twice (a diamond). The release check is a walk of the band; a transitive
walk of the bases per instance makes it quadratic. A type that wants the words of another repeats the fields.

**Alternative:** the fields of all bases (depth first, own fields last) apply to an instance; a clash of
positions is refused when the field is defined.

### More kinds of fields

**Chosen:** left open. A field is a number or an id. No second kind was added.

**Why:** every further kind (a position in the band, a length, a text) changes what the release check and the
analyst have to know, and there is no user of one yet.

### The length table beyond 255 ids

**Chosen:** unchanged: the lengths of the types are held for the ids below 256 only; `set_fixed_length` refuses
a larger id, and `fixed_length` gives none for it.

**Why:** the table is the payload of the root, 256 bytes, one byte per type, with 255 for "none". The types
that have a fixed length are the base types, which have the low ids. A larger table would be a second object.

### Taken while building, now listed here as decisions to confirm

- The register of the free ids starts with room for 4 ranges and doubles.
- `make` takes the lowest hole that fits (first fit from the bottom).
- The circle of the ids is in the order the objects were made, not in the order of the ids.
- The release check looks at no more than 64 fields of the kind id.
- The run of a field is counted by a context word of the same object.
- The schema is part of every arena made by `new_arena` (confirmed by the user, kept here for the record).
