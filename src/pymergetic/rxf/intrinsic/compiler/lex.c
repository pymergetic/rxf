/* pymergetic.rxf.intrinsic.compiler.lex — the unit.
 *
 * The header is the ABI (lex.h); this unit includes it and the
 * package face. Plain arithmetic, no libc — the snippet law.
 */
#include "pymergetic/rxf/intrinsic/compiler/lex.h"

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"

/* is the byte a letter or _ */
static int is_alpha(uint8_t c) {
    return (c >= (uint8_t)'a' && c <= (uint8_t)'z') || (c >= (uint8_t)'A' && c <= (uint8_t)'Z')
           || c == (uint8_t)'_';
}

/* is the byte a digit */
static int is_digit(uint8_t c) {
    return c >= (uint8_t)'0' && c <= (uint8_t)'9';
}

int pymergetic_rxf_intrinsic_compiler_lex(
    pymergetic_rxf_intrinsic_compiler_lex_t *cursor, pymergetic_rxf_intrinsic_compiler_token_t *out
) {
    const uint8_t *text = cursor->text;
    size_t len = cursor->text_len;
    size_t at = cursor->pos;

    /* skip whitespace */
    while (at < len && (text[at] == (uint8_t)' ' || text[at] == (uint8_t)'\n'
                        || text[at] == (uint8_t)'\t' || text[at] == (uint8_t)'\r')) {
        ++at;
    }
    if (at >= len) {
        out->kind = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_END;
        out->len = 0u;
        out->text[0] = '\0';
        out->value = 0u;
        cursor->pos = at;
        return 0;
    }

    uint8_t c = text[at];
    if (is_alpha(c)) {
        /* an identifier or a keyword */
        size_t start = at;
        while (at < len && (is_alpha(text[at]) || is_digit(text[at]))) {
            ++at;
        }
        size_t n = at - start;
        if (n >= PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX) {
            return -1; /* the spelling is too long */
        }
        out->kind = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT;
        for (size_t i = 0; i < n; ++i) {
            out->text[i] = (char)text[start + i];
        }
        out->text[n] = '\0';
        out->len = n;
        /* the keywords of the subset (round 1) */
        if ((n == 8 && out->text[0] == 'u' && out->text[1] == 'i'
             && out->text[2] == 'n' && out->text[3] == 't')
            || (n == 6 && out->text[0] == 'r' && out->text[1] == 'e')) {
            /* uint64_t / return: the two words the subset spells */
            if (out->text[0] == 'u' && out->text[4] == '6') {
                out->kind = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD;
            } else if (out->text[0] == 'r') {
                out->kind = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD;
            }
        }
        cursor->pos = at;
        return 0;
    }
    if (is_digit(c)) {
        /* a number: decimal, round 1 */
        size_t start = at;
        uint64_t value = 0u;
        while (at < len && is_digit(text[at])) {
            value = value * 10u + (uint64_t)(text[at] - (uint8_t)'0');
            ++at;
        }
        out->kind = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_NUMBER;
        size_t n = at - start;
        if (n >= PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX) {
            return -1;
        }
        for (size_t i = 0; i < n; ++i) {
            out->text[i] = (char)text[start + i];
        }
        out->text[n] = '\0';
        out->len = n;
        out->value = value;
        cursor->pos = at;
        return 0;
    }
    /* a punctuation byte: ( ) { } , ; + - * = and friends */
    out->kind = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT;
    out->text[0] = (char)c;
    out->text[1] = '\0';
    out->len = 1u;
    out->value = 0u;
    cursor->pos = at + 1u;
    return 0;
}
