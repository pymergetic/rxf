/*
 * # The lower/print loop
 *
 * The rxf language has one loop and two doors:
 * `pymergetic.rxf.intrinsic.flow.lower` reads .rx text onto
 * the band, `pymergetic.rxf.intrinsic.flow.print` writes the
 * objects back to text — the canonical form. The exactness
 * lives on the band, never in the bytes: presentation is the
 * printer's choice.
 *
 * ## lower: the read door
 *
 * Lower lays every construct of the tour subset — docstrings,
 * `##` notes, imports, consts, structs, defs — as objects under
 * the module the caller names. The ids mint in rising order;
 * the lowering is deterministic: the same band state and the
 * same text lay the same ids and offsets.
 *
 * ```python
 * from pymergetic.rxf.intrinsic.flow import lower
 *
 * made = lower(band, frontier, module_id, text)
 * assert made["refuse"] == 0  # or the word names the construct
 * ```
 *
 * A text outside the subset refuses with a word that names the
 * construct — templates, class, while, elif, enum, unknown
 * statements, unknown types, unknown names, syntax errors,
 * overflows, room. Nothing is laid on a refusal.
 *
 * ## print: the write door
 *
 * Print writes the module's laid objects back to .rx text in
 * ONE canonical spelling: 4-space indents, one blank line
 * between top-level constructs, the module's bag order. The
 * printer never reproduces a hand-written text's whitespace.
 *
 * ```python
 * from pymergetic.rxf.intrinsic.flow import print as fprint
 *
 * printed = fprint(band, module_id)
 * text = printed["text"]
 * ```
 *
 * ## The round trip
 *
 * The round-trip law, in three proofs:
 *
 * 1. THE STRONG PROOF — lower(print(O)) == O: the printed
 *    text, lowered again, lays the SAME objects.
 * 2. The text side — print(lower(T)) is the CANONICAL spelling
 *    of T: equivalent, never byte-identical.
 * 3. The printer's idempotence — print(lower(print(O))) ==
 *    print(O) as text, byte for byte.
 *
 * The tests prove all three; the .rx chapters of this API
 * documentation ({doc}`narrative_lower_print` itself included) prove
 * the loop on the documentation's own sources.
 *
 * ## Where the law lives
 *
 * The full signatures and refusal words of both doors live in
 * the flow sections of the reference; the subset table and the
 * operator slots live in {doc}`../architecture/language`. The
 * canonical form is documented in `flow/print.h` — the header
 * is the truth.
 */
