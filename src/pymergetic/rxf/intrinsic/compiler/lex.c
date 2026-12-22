/* pymergetic.rxf.intrinsic.compiler.lex — the unit.
 *
 * The header is the ABI (lex.h); this unit includes it and the
 * package face. Plain arithmetic, no libc — the snippet law.
 *
 * The keywords of round 2: uint64_t, return, while, if, else.
 *
 * Round 7 (the door-shape round): the lexer skips what a real
 * unit carries before its law — the block comment (a star-slash
 * pair, no nesting), the line comment (two slashes) and the
 * preprocessor line (a hash at the line start; includes ride the
 * header law, the compiler never reads them: the unit text names
 * the door, the Impl include list names the headers — code.md).
 * The types of the doors join the keywords: int, size_t, uint8_t,
 * uint16_t, uint32_t (a pointer spelling names the type then the
 * star operator; the parser treats every door value as a u64 —
 * code.md: a pointer is a u64).
 *
 * Round 10 (the struct round): the dot is a one-byte punct
 * (lay.total_len — a member access; the parser reads it, see
 * parse.c for the member decision). Nothing else changes: the
 * door units of this round spell no arrow, no loop jump.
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

    /* skip whitespace, comments and preprocessor lines — the
     * round 7 law: what a real unit carries before its law is
     * not of the grammar */
    for (;;) {
        while (at < len && (text[at] == (uint8_t)' ' || text[at] == (uint8_t)'\n'
                            || text[at] == (uint8_t)'\t' || text[at] == (uint8_t)'\r')) {
            ++at;
        }
        if (at + 1u < len && text[at] == (uint8_t)'/' && text[at + 1u] == (uint8_t)'*') {
            /* the block comment: ends at the closing star-slash */
            at += 2u;
            while (at + 1u < len
                   && !(text[at] == (uint8_t)'*' && text[at + 1u] == (uint8_t)'/')) {
                ++at;
            }
            if (at + 1u >= len) {
                return -1; /* the comment never closes */
            }
            at += 2u;
            continue;
        }
        if (at + 1u < len && text[at] == (uint8_t)'/' && text[at + 1u] == (uint8_t)'/') {
            /* the line comment: ends at the newline */
            while (at < len && text[at] != (uint8_t)'\n') {
                ++at;
            }
            continue;
        }
        if (text[at] == (uint8_t)'#') {
            /* the preprocessor line (an include, a define): the
             * compiler never reads it — skip to the newline */
            while (at < len && text[at] != (uint8_t)'\n') {
                ++at;
            }
            continue;
        }
        break;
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
        /* the keywords of the subset (round 2) and the door
         * types (round 7): every door value is a u64 — a pointer
         * is a u64 (code.md); int, size_t and the fixed widths
         * name the same slot kind. Round 10 adds nothing here:
         * continue/break and int64_t stay for the round that
         * proves them. */
        if (spells(out->text, n, "uint64_t") || spells(out->text, n, "return")
            || spells(out->text, n, "while") || spells(out->text, n, "if")
            || spells(out->text, n, "else") || spells(out->text, n, "int")
            || spells(out->text, n, "size_t") || spells(out->text, n, "uint8_t")
            || spells(out->text, n, "uint16_t") || spells(out->text, n, "uint32_t")) {
            out->kind = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD;
        }
        cursor->pos = at;
        return 0;
    }
    if (is_digit(c)) {
        /* a number: decimal or hex (the 0x spellings — magic.md's
         * stamp writes 0x216A6230667872ull), its suffix (u, U, l,
         * L — the C spellings 0u, 8ull) rides after the digits and
         * names no separate token; the value is the digits alone */
        size_t start = at;
        uint64_t value = 0u;
        if (at + 1u < len && text[at] == (uint8_t)'0'
            && (text[at + 1u] == (uint8_t)'x' || text[at + 1u] == (uint8_t)'X')) {
            at += 2u;
            while (at < len
                   && (is_digit(text[at])
                       || (text[at] >= (uint8_t)'a' && text[at] <= (uint8_t)'f')
                       || (text[at] >= (uint8_t)'A' && text[at] <= (uint8_t)'F'))) {
                uint8_t d = text[at];
                uint64_t v;
                if (is_digit(d)) {
                    v = (uint64_t)(d - (uint8_t)'0');
                } else if (d >= (uint8_t)'a') {
                    v = (uint64_t)(d - (uint8_t)'a') + 10u;
                } else {
                    v = (uint64_t)(d - (uint8_t)'A') + 10u;
                }
                value = value * 16u + v;
                ++at;
            }
        } else {
            while (at < len && is_digit(text[at])) {
                value = value * 10u + (uint64_t)(text[at] - (uint8_t)'0');
                ++at;
            }
        }
        while (at < len
               && (text[at] == (uint8_t)'u' || text[at] == (uint8_t)'U'
                   || text[at] == (uint8_t)'l' || text[at] == (uint8_t)'L')) {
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
     * Two-byte: == != <= >= && || (an = alone is assignment; the
     * single & the parser reads is the address-of, never a
     * mask). Round 10: the dot joins the one-byte set — the
     * member access of the door bodies. */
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
    /* the one-byte punctuation: ( ) { } [ ] , ; + - * = < > ! / % & .
     * (the & alone is the address-of; && is the two-byte and;
     * the . alone is the member access — round 10) */
    out->kind = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT;
    out->text[0] = (char)c;
    out->text[1] = '\0';
    out->len = 1u;
    cursor->pos = at + 1u;
    return 0;
}
