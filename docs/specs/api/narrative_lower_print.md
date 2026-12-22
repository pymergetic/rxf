# The lower/print loop

The lower/print loop: one loop, two doors, one truth on the band. flow.lower reads .rx
text onto the band; flow.print writes the objects back to text — the canonical form.
The exactness lives on the band, never in the bytes: presentation is the printer's
choice.

**`CANONICAL_INDENT` = 4** — The printer's indent: 4 spaces per level.

## lower — the read door

Lower lays every construct of the tour subset — docstrings, notes, imports, consts,
structs, defs — as objects under the module the caller names. The ids mint in rising
order; the lowering is deterministic: the same band state and the same text lay the
same ids and offsets.

## What refuses

A text outside the subset refuses with a word that names the construct — templates,
class, unknown statements, unknown types, unknown names, syntax errors, overflows,
room. Nothing is laid on a refusal.

## print — the write door

Print writes the module's laid objects back to .rx text in ONE canonical spelling:
4-space indents, one blank line between top-level constructs, the module's bag order.
The printer never reproduces a hand-written text's whitespace.

## The round trip

The round-trip law holds in three proofs. First, the strong proof: lower(print(O))
equals O — the printed text, lowered again, lays the SAME objects. Second, the text
side — print(lower(T)) is the CANONICAL spelling of T — equivalent, never
byte-identical. Third, the printer's idempotence — print(lower(print(O))) equals
print(O) as text, byte for byte.

## Where the law lives

The full signatures and refusal words of both doors live in the flow sections of the
reference; the subset table and the operator slots live in the architecture language
page. The canonical form is documented in flow/print.h — the header is the truth. This
documentation itself proves the loop: every narrative chapter is a .rx source, lowered
at build to the band objects this page renders from.

## The doors of this chapter

- {doc}`compiler` — `from pymergetic.rxf.intrinsic.compiler import compile`.

