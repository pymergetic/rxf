/* pymergetic.rxf.intrinsic.compiler.lex — text to tokens.
 *
 * The job (docs/specs/architecture/intrinsics.md — The
 * compiler): the first stage. Streaming law (intrinsics.md —
 * Streaming): a cursor in, a token at a time — nothing slurps
 * the whole input. The lexer is a helper of the parse door and a
 * Face of its own (upgrades re-point one stage at a time).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPILER_LEX_H
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_LEX_H

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The lex cursor: where the read stands. Start at pos 0; each
 * step answers one token and moves on. */
typedef struct {
    const uint8_t *text; /* the source text */
    size_t text_len;     /* the source text's length in bytes */
    size_t pos;          /* the read cursor */
} pymergetic_rxf_intrinsic_compiler_lex_t;

/* Read the next token. Returns 0 on success; -1 on a malformed
 * spelling (a token longer than TOKEN_MAX). TOKEN_END answers
 * the end of the text. */
int pymergetic_rxf_intrinsic_compiler_lex(
    pymergetic_rxf_intrinsic_compiler_lex_t *cursor, pymergetic_rxf_intrinsic_compiler_token_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compiler {
using lex_t = pymergetic_rxf_intrinsic_compiler_lex_t;

static inline int lex(lex_t &cursor, token_t &out) {
    return pymergetic_rxf_intrinsic_compiler_lex(&cursor, &out);
}
} /* namespace pymergetic::rxf::intrinsic::compiler */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPILER_LEX_H */
