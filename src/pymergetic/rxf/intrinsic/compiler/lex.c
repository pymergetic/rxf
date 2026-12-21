/* pymergetic.rxf.intrinsic.compiler.lex — the unit.
 *
 * The header is the ABI (lex.h); this unit includes it and the
 * package face. Plain arithmetic, no libc — the snippet law.
 *
 * The keywords of round 2: uint64_t, return, while, if, else.
 */
#include "pymergetic/rxf/intrinsic/compiler/lex.h"

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include <stddef.h>
#include <stdint.h>

/* is the byte a letter or _ */
static int is_alpha(uint8_t c) {
    return (c >= (uint8_t)'a' && c <= (uint8_t)'z') || (c >= (uint8_t)'A' && c <= (uint8_t)'Z')
           || c == (uint8_t)'_';
}

/* is the byte a digit */
static int is_digit(uint8_t c) {
    return c >= (uint8_t)'0' && c <= (uint8_t)'9';
}

/* does the spelling equal the word? */
static int spells(const char *text, size_t len, const char *word) {
    size_t i = 0u;
    while (i < len && word[i] != '\0' && text[i] == word[i]) {
        ++i;
    }
    return i == len && word[i] == '\0';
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
        out->value = 0u;
        /* the keywords of the subset (round 2) */
        if (spells(out->text, n, "uint64_t") || spells(out->text, n, "return")
            || spells(out->text, n, "while") || spells(out->text, n, "if")
            || spells(out->text, n, "else")) {
            out->kind = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD;
        }
        cursor->pos = at;
        return 0;
    }
    if (is_digit(c)) {
        /* a number: decimal */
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
    /* punctuation: the one-byte and two-byte operators.
     * Two-byte: == != <= >= && || (an = alone is assignment, a
     * & or | alone is not of the subset — refused by the parser
     * as an unknown expression). */
    out->value = 0u;
    if (at + 1u < len) {
        uint8_t d = text[at + 1u];
        if ((c == (uint8_t)'=' && d == (uint8_t)'=') || (c == (uint8_t)'!' && d == (uint8_t)'=')
            || (c == (uint8_t)'<' && d == (uint8_t)'=')
            || (c == (uint8_t)'>' && d == (uint8_t)'=')
            || (c == (uint8_t)'&' && d == (uint8_t)'&')
            || (c == (uint8_t)'|' && d == (uint8_t)'|')) {
            out->kind = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT;
            out->text[0] = (char)c;
            out->text[1] = (char)d;
            out->text[2] = '\0';
            out->len = 2u;
            cursor->pos = at + 2u;
            return 0;
        }
    }
    /* the one-byte punctuation: ( ) { } [ ] , ; + - * = < > ! / % */
    out->kind = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT;
    out->text[0] = (char)c;
    out->text[1] = '\0';
    out->len = 1u;
    cursor->pos = at + 1u;
    return 0;
}
