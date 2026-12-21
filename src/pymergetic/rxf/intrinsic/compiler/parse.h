/* pymergetic.rxf.intrinsic.compiler.parse — tokens to the tree
 * of the unit.
 *
 * The job (docs/specs/architecture/intrinsics.md — The
 * compiler): the second stage. The tree of round 1 is one
 * function of the subset (the package face names its shape):
 * parameters, a return expression of + - * over parameters and
 * numbers. Streaming law: a small stack — the parser refuses
 * what does not fit (MAX_NODES), it never slurps.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPILER_PARSE_H
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_PARSE_H

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Parse one function of the subset out of the text:
 *
 *   uint64_t name(uint64_t a, uint64_t b) { return a + b * 2; }
 *
 * Returns 0 on success; -1 on a syntax error or when the tree
 * does not fit. out answers the function: name, parameters, the
 * expression tree. */
int pymergetic_rxf_intrinsic_compiler_parse(
    const uint8_t *text, size_t text_len, pymergetic_rxf_intrinsic_compiler_function_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compiler {
static inline int parse(const uint8_t *text, size_t text_len, function_t &out) {
    return pymergetic_rxf_intrinsic_compiler_parse(text, text_len, &out);
}
} /* namespace pymergetic::rxf::intrinsic::compiler */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPILER_PARSE_H */
