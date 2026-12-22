/* pymergetic.rxf.intrinsic.flow.print — the print door of the
 * rxf language: band objects back to .rx text (language.md —
 * the lowering: "one loop, two doors, one truth on the band").
 * The mirror of lower: the same constructs, the same order.
 *
 * THE CANONICAL FORM (the owner's law, settled): the printer
 * emits ONE canonical spelling, documented here —
 *   - indentation: 4 spaces per level
 *   - blank lines: one blank line BETWEEN top-level constructs;
 *     none inside a def body or a struct's field list
 *   - construct order: the module's bag order (the lay order)
 *   - docstrings: `"""…"""` on one line, right after the head
 *     they document — multi-line docstrings print their embedded
 *     newlines inside the same marks (one doc object, its lines
 *     joined)
 *   - notes: `## …` one per line, at their bag place
 *   - imports: `from PATH import n1, n2` — one line per path
 *   - consts: `TYPE NAME = NUMBER`
 *   - enums: `enum Name:` + the members `    name = value`
 *     (the member value objects under the enum's Impl)
 *   - structs: `struct Name:` + the fields `    TYPE name`
 *   - defs: `def [TYPE] NAME(params) [recursion WORD]:` + the
 *     statements
 *   - fn bindings: `Fn<RET(PARAMS)> name = defname` (a named
 *     value object whose payload word names the function's
 *     Face id)
 *   - statements: the while line (`while left OP right:`), the
 *     elif chain (`elif` arms reconstructed from the nested
 *     branch steps), the numbers (the literal's word rides the
 *     value object; the printer spells it decimal — the round
 *     trip holds on the OBJECTS)
 * The printer never reproduces a hand-written text's whitespace —
 * presentation (whitespace, blank lines, `#` comments) is the
 * printer's choice (language.md: `#` vanishes in the round trip).
 *
 * THE ROUND-TRIP LAW (the corrected proof, language.md):
 *   1. THE STRONG PROOF — objects: lower(print(O)) == O: the
 *      printed text, lowered again, lays the SAME objects — same
 *      count, kinds, names, values, words, step streams. The
 *      exactness lives ON THE BAND.
 *   2. THE TEXT SIDE — print(lower(T)) is the CANONICAL spelling
 *      of T: equivalent, never byte-identical to a hand-written
 *      sample. The object mirror asserts it:
 *      lower(print(lower(T))) == lower(T).
 *   3. THE PRINTER'S IDEMPOTENCE — print(lower(print(O))) ==
 *      print(O) AS TEXT, byte for byte: the printer versus
 *      itself.
 *
 * THE REFUSED CONSTRUCTS: everything lower refuses, print
 * refuses too — an object shape outside the subset (a binary-
 * carrying Impl, an unknown statement kind in a stream) refuses
 * with the word that names it.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_H
#define PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the refusal words of the door (mirroring lower's) */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE 0u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE 1u  /* an object the subset does not carry */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM 2u /* an unknown step kind */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_ROOM 3u    /* the text does not fit */

/* the answer of a print */
typedef struct {
    uint64_t refuse;   /* 0: printed; else the word above */
    size_t text_len;   /* how many bytes the text holds */
} pymergetic_rxf_intrinsic_flow_printed_t;

/* Print the module's laid objects back to .rx text (the canon-
 * ical form above). module_id names the module node whose bag
 * the lowering filled; the text lands in out_text (room for
 * out_len bytes; the caller owns the buffer — the streaming law:
 * the printer never slurps, it writes what fits and refuses
 * with REFUSE_ROOM when it does not).
 *
 * The recursion clause prints when the def's recursion frame
 * object carries a non-0 word; `recursion none` prints when the
 * word is the NONE constant.
 *
 * Returns 0 with out->refuse naming the construct on a refusal
 * (nothing is written); -1 on malformed arguments. */
int pymergetic_rxf_intrinsic_flow_print(
    const uint8_t *band, size_t band_len, uint64_t module_id, uint8_t *out_text, size_t out_len,
    pymergetic_rxf_intrinsic_flow_printed_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::flow {
using printed_t = pymergetic_rxf_intrinsic_flow_printed_t;

static inline int print(
    const uint8_t *band, size_t band_len, uint64_t module_id, uint8_t *out_text, size_t out_len,
    printed_t &out
) {
    return pymergetic_rxf_intrinsic_flow_print(band, band_len, module_id, out_text, out_len, &out);
}
} /* namespace pymergetic::rxf::intrinsic::flow */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_H */
