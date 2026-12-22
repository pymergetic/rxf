/* pymergetic.rxf.intrinsic.flow.lower — the unit.
 *
 * The header is the ABI (lower.h); this unit includes it and the
 * doors it calls: mint (the ids), make/write (the objects land),
 * band.write (fresh space), find (the import resolution),
 * lookup (the id door), word_get/set (the tree words). The
 * lexer/parser shape follows compiler/lex.c+parse.c (the
 * streaming law: small fixed stacks, refuse on overflow) — the
 * .rx grammar is THIS file's own; compiler/lex.c and
 * compiler/parse.c stay untouched.
 *
 * THE LAY ORDER (lower.h — the id order): the text's constructs
 * mint and lay in source order; a Face's Impl is minted beside
 * the Face BEFORE its children (the children link the Impl), a
 * def's frame objects (recursion, status, params, locals,
 * temporaries, the refuse words) mint in one family and lay in
 * mint order. The lowering is deterministic: the same band state
 * and the same text lay the same ids (round D's proof law).
 *
 * THE FRAME LAW (flow.md — references are ids): a def's parameters,
 * locals and translator temporaries are VALUE OBJECTS under the
 * def's Impl, laid in this order: recursion, status, then the
 * source order of params/locals/temps. The stream's argv words
 * name the PARAM objects; the callee's answer lands in the
 * caller's result object (the slot door writes it), and `return
 * p.length` lowers to field.get(p, length) -> status' discard
 * partner? No — the honest MVP: the return expression's word
 * lands in the status object and the RETURN answers it (the
 * run's last_word law).
 */
#include "pymergetic/rxf/intrinsic/flow/lower.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/intrinsic/op/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* the character helpers (the snippet law: no libc)                    */
/* ------------------------------------------------------------------ */

static int is_alpha(uint8_t c) {
    return (c >= (uint8_t)'a' && c <= (uint8_t)'z') || (c >= (uint8_t)'A' && c <= (uint8_t)'Z')
           || c == (uint8_t)'_';
}

static int is_digit(uint8_t c) {
    return c >= (uint8_t)'0' && c <= (uint8_t)'9';
}

static int spells(const uint8_t *text, size_t len, const char *word) {
    size_t i = 0u;
    while (i < len && word[i] != '\0' && text[i] == (uint8_t)word[i]) {
        ++i;
    }
    return i == len && word[i] == '\0';
}

static size_t c_strlen(const char *s) {
    size_t n = 0u;
    while (s[n] != '\0') {
        ++n;
    }
    return n;
}

static int c_streq(const char *a, const uint8_t *b, size_t blen) {
    size_t alen = c_strlen(a);
    if (alen != blen) {
        return 0;
    }
    for (size_t i = 0u; i < blen; ++i) {
        if ((uint8_t)a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

/* CamelCase text → lowercase band path (the struct Face name) */
static uint8_t lower_byte(uint8_t c) {
    if (c >= (uint8_t)'A' && c <= (uint8_t)'Z') {
        return (uint8_t)(c + ((uint8_t)'a' - (uint8_t)'A'));
    }
    return c;
}

/* ------------------------------------------------------------------ */
/* the caps and shapes                                                 */
/* ------------------------------------------------------------------ */

#define LOWER_NONE 0xFFFFu

#define NODE_DOC 0u
#define NODE_NOTE 1u
#define NODE_IMPORT 2u
#define NODE_CONST 3u
#define NODE_STRUCT 4u
#define NODE_FIELD 5u
#define NODE_DEF 6u
#define NODE_DECL 7u     /* a param (scalar 0xFF) or a local (scalar: width) */
#define NODE_ASSIGN 8u
#define NODE_IF 9u
#define NODE_REFUSE 10u
#define NODE_RETURN 11u

#define LOWER_MAX_LINE 400u
#define LOWER_MAX_LINES 200u
#define LOWER_MAX_NAME 64u
#define LOWER_MAX_PATH 192u
#define LOWER_MAX_NODES 160u
#define LOWER_MAX_FIELDS 16u
#define LOWER_MAX_PARAMS 6u
#define LOWER_MAX_LOCALS 32u
#define LOWER_MAX_SYMBOLS 96u
#define LOWER_MAX_STREAM 512u
#define LOWER_MAX_TEXT 8192u
#define LOWER_MAX_WORDS 16u        /* one make's word room (the family sets) */
#define LOWER_PARAM_MARK 0xFFu      /* the DECL scalar mark of a parameter */

typedef struct {
    uint8_t kind;
    uint8_t scalar;      /* DECL: the width bytes / LOWER_PARAM_MARK; CONST: unused */
    uint8_t cond_op;     /* IF: the slot word */
    uint8_t nparams;     /* DEF: how many param DECL children follow */
    uint64_t value;      /* CONST: the number; DEF: the recursion clause word */
    uint16_t line;
    uint16_t parent;
    uint16_t name;
    uint16_t type;       /* the type spelling index */
    uint16_t base;       /* IF/RETURN: the base name; ASSIGN: the target base */
    uint16_t attr;       /* IF/RETURN/ASSIGN: the attribute spelling */
    uint16_t rhs;        /* ASSIGN/IF: the right-hand base */
    uint16_t rhs_attr;   /* ASSIGN/IF: the right-hand attribute */
    uint16_t body_start; /* STRUCT: its fields; DEF: its statements; IF: its block */
    uint16_t body_end;
    uint16_t text_at;    /* DOC/NOTE/IMPORT: the payload start in texts[] */
    uint16_t text_len;
    uint16_t doc;        /* the construct's doc node (LOWER_NONE: none) */
} node_t;

typedef struct {
    node_t nodes[LOWER_MAX_NODES];
    uint16_t nnodes;
    char names[LOWER_MAX_SYMBOLS][LOWER_MAX_NAME];
    uint16_t nnames;
    char texts[LOWER_MAX_TEXT];
    size_t texts_used;
} parse_t;

typedef struct {
    uint16_t indent;
    uint16_t at;
    uint16_t len;
} line_t;

/* ------------------------------------------------------------------ */
/* the arena                                                           */
/* ------------------------------------------------------------------ */

static uint16_t name_add(parse_t *p, const uint8_t *at, size_t len) {
    if (len == 0u || len >= LOWER_MAX_NAME) {
        return LOWER_NONE;
    }
    for (uint16_t i = 0u; i < p->nnames; ++i) {
        if (c_strlen(p->names[i]) == len) {
            size_t j = 0u;
            for (; j < len; ++j) {
                if ((uint8_t)p->names[i][j] != at[j]) {
                    break;
                }
            }
            if (j == len) {
                return i;
            }
        }
    }
    if (p->nnames >= LOWER_MAX_SYMBOLS) {
        return LOWER_NONE;
    }
    for (size_t j = 0u; j < len; ++j) {
        p->names[p->nnames][j] = (char)at[j];
    }
    p->names[p->nnames][len] = '\0';
    return p->nnames++;
}

static int text_add(parse_t *p, const uint8_t *at, size_t len, uint16_t *out_at) {
    if (p->texts_used + len + 1u > LOWER_MAX_TEXT) {
        return -1;
    }
    uint16_t start = (uint16_t)p->texts_used;
    for (size_t i = 0u; i < len; ++i) {
        p->texts[p->texts_used++] = (char)at[i];
    }
    p->texts_used += 1u; /* the NUL: C strings for make's name bytes */
    *out_at = start;
    return 0;
}

static uint16_t node_add(parse_t *p, uint8_t kind, uint16_t line, uint16_t parent) {
    if (p->nnodes >= LOWER_MAX_NODES) {
        return LOWER_NONE;
    }
    node_t *n = &p->nodes[p->nnodes];
    n->kind = kind;
    n->scalar = 0u;
    n->cond_op = 0u;
    n->nparams = 0u;
    n->value = 0u;
    n->line = line;
    n->parent = parent;
    n->name = LOWER_NONE;
    n->type = LOWER_NONE;
    n->base = LOWER_NONE;
    n->attr = LOWER_NONE;
    n->rhs = LOWER_NONE;
    n->rhs_attr = LOWER_NONE;
    n->body_start = LOWER_NONE;
    n->body_end = LOWER_NONE;
    n->text_at = LOWER_NONE;
    n->text_len = 0u;
    n->doc = LOWER_NONE;
    return p->nnodes++;
}

/* ------------------------------------------------------------------ */
/* the line splitter and the word cursor                              */
/* ------------------------------------------------------------------ */

static int lines_split(
    const uint8_t *text, size_t text_len, line_t *out, size_t max_lines, size_t *out_n
) {
    size_t at = 0u;
    size_t n = 0u;
    while (at < text_len) {
        size_t start = at;
        while (at < text_len && text[at] != (uint8_t)'\n') {
            ++at;
        }
        size_t len = at - start;
        if (at < text_len) {
            ++at;
        }
        while (len > 0u && text[start + len - 1u] == (uint8_t)'\r') {
            --len;
        }
        if (n >= max_lines) {
            return -1;
        }
        out[n].at = (uint16_t)start;
        out[n].len = (uint16_t)len;
        out[n].indent = 0u;
        ++n;
    }
    *out_n = n;
    return 0;
}

typedef struct {
    const uint8_t *line;
    size_t len;
    size_t at;
} words_t;

static void words_start(words_t *w, const uint8_t *line, size_t len) {
    w->line = line;
    w->len = len;
    w->at = 0u;
}

static int words_next(words_t *w, const uint8_t **out_start, size_t *out_len) {
    while (w->at < w->len && (w->line[w->at] == (uint8_t)' ' || w->line[w->at] == (uint8_t)'\t')) {
        ++w->at;
    }
    if (w->at >= w->len) {
        return 0;
    }
    size_t start = w->at;
    while (w->at < w->len && w->line[w->at] != (uint8_t)' ' && w->line[w->at] != (uint8_t)'\t') {
        ++w->at;
    }
    *out_start = w->line + start;
    *out_len = w->at - start;
    return 1;
}

static int line_ends_colon(const uint8_t *line, size_t len) {
    return len != 0u && line[len - 1u] == (uint8_t)':';
}

static int number_of(const uint8_t *at, size_t len, uint64_t *out) {
    if (len == 0u || len > 20u) {
        return -1;
    }
    uint64_t v = 0u;
    for (size_t i = 0u; i < len; ++i) {
        if (!is_digit(at[i])) {
            return -1;
        }
        v = (v * 10u) + (uint64_t)(at[i] - (uint8_t)'0');
    }
    *out = v;
    return 0;
}

static int scalar_width_of(const char *name, uint8_t *out) {
    if (c_streq(name, (const uint8_t *)"u8", 2u)) {
        *out = 1u;
        return 0;
    }
    if (c_streq(name, (const uint8_t *)"u16", 3u)) {
        *out = 2u;
        return 0;
    }
    if (c_streq(name, (const uint8_t *)"u32", 3u)) {
        *out = 4u;
        return 0;
    }
    if (c_streq(name, (const uint8_t *)"u64", 3u)) {
        *out = 8u;
        return 0;
    }
    return -1;
}

static int cond_slot_of(const uint8_t *at, size_t len, uint8_t *out) {
    if (len == 1u) {
        if (at[0] == (uint8_t)'>') {
            *out = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GT;
            return 0;
        }
        if (at[0] == (uint8_t)'<') {
            *out = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LT;
            return 0;
        }
        if (at[0] == (uint8_t)'=') {
            *out = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_EQ;
            return 0;
        }
    }
    if (len == 2u && at[0] == (uint8_t)'>' && at[1] == (uint8_t)'=') {
        *out = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GE;
        return 0;
    }
    if (len == 2u && at[0] == (uint8_t)'<' && at[1] == (uint8_t)'=') {
        *out = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LE;
        return 0;
    }
    if (len == 2u && at[0] == (uint8_t)'!' && at[1] == (uint8_t)'=') {
        *out = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NE;
        return 0;
    }
    return -1;
}

/* ------------------------------------------------------------------ */
/* the def head parse                                                  */
/* ------------------------------------------------------------------ */

typedef struct {
    uint16_t type;
    uint16_t name;
} param_t;

static int params_parse(parse_t *p, const uint8_t *at, size_t len, param_t *out, unsigned *out_n) {
    unsigned n = 0u;
    size_t i = 0u;
    while (i < len) {
        while (i < len && at[i] == (uint8_t)' ') {
            ++i;
        }
        size_t start = i;
        while (i < len && at[i] != (uint8_t)' ' && at[i] != (uint8_t)',') {
            ++i;
        }
        if (start == i) {
            break;
        }
        uint16_t type = name_add(p, at + start, i - start);
        if (type == LOWER_NONE) {
            return -1;
        }
        while (i < len && at[i] == (uint8_t)' ') {
            ++i;
        }
        start = i;
        while (i < len && at[i] != (uint8_t)',' && at[i] != (uint8_t)' ') {
            ++i;
        }
        if (start == i) {
            return -1;
        }
        uint16_t name = name_add(p, at + start, i - start);
        if (name == LOWER_NONE) {
            return -1;
        }
        if (n >= LOWER_MAX_PARAMS) {
            return -1;
        }
        out[n].type = type;
        out[n].name = name;
        ++n;
        while (i < len && (at[i] == (uint8_t)',' || at[i] == (uint8_t)' ')) {
            ++i;
        }
    }
    *out_n = n;
    return 0;
}

/* def [TYPE] NAME(PARAMS) [recursion WORD] : — the cursor sits at
 * the first word after `def`. The colon may hug the last word. */
static int def_head_parse(
    parse_t *p, const uint8_t *raw, size_t raw_len, uint16_t *out_ret, uint16_t *out_name,
    param_t *out_params, unsigned *out_nparams, uint64_t *out_recursion
) {
    *out_ret = LOWER_NONE;
    *out_recursion = LOWER_NONE;

    /* the head: [TYPE] NAME '(' params ')' [recursion WORD] ':'
     * — raw text, the '(' may hug the name */
    size_t at = 0u;
    /* the first spelling */
    while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
        ++at;
    }
    size_t first_start = at;
    while (at < raw_len && raw[at] != (uint8_t)' ' && raw[at] != (uint8_t)'\t'
           && raw[at] != (uint8_t)'(') {
        ++at;
    }
    if (first_start == at) {
        return -1;
    }
    uint16_t first = name_add(p, raw + first_start, at - first_start);
    if (first == LOWER_NONE) {
        return -1;
    }
    /* spaces */
    while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
        ++at;
    }
    if (at < raw_len && raw[at] == (uint8_t)'(') {
        /* NAME( — no return type */
        *out_name = first;
    } else {
        /* TYPE NAME( — the first word was the return type */
        size_t second_start = at;
        while (at < raw_len && raw[at] != (uint8_t)' ' && raw[at] != (uint8_t)'\t'
               && raw[at] != (uint8_t)'(') {
            ++at;
        }
        if (second_start == at) {
            return -1;
        }
        *out_ret = first;
        uint16_t nm = name_add(p, raw + second_start, at - second_start);
        if (nm == LOWER_NONE) {
            return -1;
        }
        *out_name = nm;
        while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
            ++at;
        }
        if (at >= raw_len || raw[at] != (uint8_t)'(') {
            return -1;
        }
    }

    /* the params: from after the '(' to the matching ')' */
    size_t ps = at + 1u;
    size_t scan = ps;
    while (scan < raw_len && raw[scan] != (uint8_t)')') {
        ++scan;
    }
    if (scan >= raw_len) {
        return -1;
    }
    size_t pe = scan;
    while (pe > ps && raw[pe - 1u] == (uint8_t)' ') {
        --pe;
    }
    if (params_parse(p, raw + ps, pe - ps, out_params, out_nparams) != 0) {
        return -1;
    }
    at = scan + 1u;

    /* recursion WORD and the colon (the colon may hug `)`) */
    for (;;) {
        while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
            ++at;
        }
        if (at >= raw_len) {
            return -1;
        }
        if (raw[at] == (uint8_t)':') {
            ++at;
            /* the colon must end the line (past it: only spaces) */
            while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
                ++at;
            }
            return (at == raw_len) ? 0 : -1;
        }
        if (raw[at] == (uint8_t)'r') {
            /* the recursion clause */
            size_t ws = at;
            while (at < raw_len && raw[at] != (uint8_t)' ' && raw[at] != (uint8_t)'\t'
                   && raw[at] != (uint8_t)':') {
                ++at;
            }
            if (!spells(raw + ws, at - ws, "recursion")) {
                return -1;
            }
            while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
                ++at;
            }
            size_t cs = at;
            while (at < raw_len && raw[at] != (uint8_t)' ' && raw[at] != (uint8_t)'\t'
                   && raw[at] != (uint8_t)':') {
                ++at;
            }
            if (spells(raw + cs, at - cs, "none")) {
                *out_recursion = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_NONE;
            } else if (spells(raw + cs, at - cs, "tail")) {
                *out_recursion = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_TAIL;
            } else if (spells(raw + cs, at - cs, "unbounded")) {
                *out_recursion = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_UNBOUNDED;
            } else {
                uint64_t n = 0u;
                if (number_of(raw + cs, at - cs, &n) != 0 || n > 0xFFFFu) {
                    return -1;
                }
                *out_recursion = n;
            }
            continue;
        }
        return -1;
    }
}

/* NAME or NAME.attr or NUMBER */
static int expr_side_parse(
    parse_t *p, words_t *w, uint16_t *out_name, uint16_t *out_attr, uint64_t *out_number,
    int *out_is_number
) {
    const uint8_t *word = 0;
    size_t wlen = 0u;
    if (!words_next(w, &word, &wlen)) {
        return -1;
    }
    *out_is_number = 0;
    *out_attr = LOWER_NONE;
    if (is_digit(word[0])) {
        if (number_of(word, wlen, out_number) != 0) {
            return -1;
        }
        *out_is_number = 1;
        return 0;
    }
    if (!is_alpha(word[0])) {
        return -1;
    }
    const uint8_t *dot = 0;
    for (size_t i = 0u; i < wlen; ++i) {
        if (word[i] == (uint8_t)'.') {
            dot = word + i;
            break;
        }
    }
    if (dot == 0) {
        *out_name = name_add(p, word, wlen);
        return (*out_name == LOWER_NONE) ? -1 : 0;
    }
    size_t after = (size_t)(dot + 1u - word);
    if (after >= wlen) {
        return -1;
    }
    for (size_t i = after; i < wlen; ++i) {
        if (word[i] == (uint8_t)'.') {
            return -1; /* a second dot: outside the subset */
        }
    }
    *out_name = name_add(p, word, (size_t)(dot - word));
    if (*out_name == LOWER_NONE) {
        return -1;
    }
    *out_attr = name_add(p, dot + 1u, wlen - after);
    return (*out_attr == LOWER_NONE) ? -1 : 0;
}

/* ------------------------------------------------------------------ */
/* the module parse: lines to nodes                                    */
/* ------------------------------------------------------------------ */

static uint64_t parse_module(
    parse_t *p, const uint8_t *text, size_t text_len, line_t *lines, size_t nlines
) {
    (void)text_len;
    uint16_t module_doc = LOWER_NONE;
    uint16_t open_node = LOWER_NONE;   /* the struct/def owning the body */
    uint8_t open_kind = 0u;            /* NODE_STRUCT or NODE_DEF */
    uint16_t body_indent = 0u;          /* the indent its statements carry */

    for (size_t li = 0u; li < nlines; ++li) {
        line_t *l = &lines[li];
        const uint8_t *line = text + l->at;

        size_t at = 0u;
        while (at < l->len && line[at] == (uint8_t)' ') {
            ++at;
        }
        if ((at & 3u) != 0u || (at / 4u) > 8u) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
        }
        uint16_t indent = (uint16_t)(at / 4u);
        size_t rest_len = l->len - at;
        const uint8_t *rest = line + at;
        if (rest_len == 0u) {
            continue;
        }

        /* the presentation: docstring, notes, comments */
        if (rest_len >= 6u && spells(rest, 3u, "\"\"\"")
            && spells(rest + rest_len - 3u, 3u, "\"\"\"")) {
            /* THE DOC LAW: a docstring is a child of the node it
             * FOLLOWS — the last construct laid at this indent —
             * except the module's own doc (the first statement
             * of the text, before any construct stands). A node
             * carries at most one doc (language.md: "one per
             * node"). */
            uint16_t owner = LOWER_NONE;
            if (p->nnodes != 0u) {
                /* the owner: the LAST construct node whose indent is
                 * <= the doc's — a body doc (indent 1) belongs to the
                 * head (indent 0) whose body it opens; a head doc
                 * (indent 0) belongs to the previous head at 0 */
                for (uint16_t k = (uint16_t)(p->nnodes); k > 0u; --k) {
                    node_t *m = &p->nodes[k - 1u];
                    if (m->kind == NODE_DOC || m->kind == NODE_NOTE) {
                        continue; /* a doc/note owns nothing */
                    }
                    uint16_t m_indent = 0u;
                    {
                        line_t *ml = &lines[m->line];
                        size_t mi = 0u;
                        while (mi < ml->len && text[ml->at + mi] == (uint8_t)' ') {
                            ++mi;
                        }
                        m_indent = (uint16_t)(mi / 4u);
                    }
                    if (m_indent <= indent) {
                        /* a body member (field/statement) never owns
                         * a doc — the doc follows the HEAD line of
                         * the construct whose body it is */
                        if (m->kind == NODE_FIELD || m->kind == NODE_DECL
                            || m->kind == NODE_ASSIGN || m->kind == NODE_IF
                            || m->kind == NODE_REFUSE || m->kind == NODE_RETURN) {
                            continue; /* keep walking to the head */
                        }
                        owner = (uint16_t)(k - 1u);
                        break;
                    }
                }
            }
            /* the module doc: no construct stands yet, or only
             * notes/docs precede at the top */
            if (owner == LOWER_NONE && indent == 0u) {
                if (module_doc != LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint16_t doc = node_add(p, NODE_DOC, (uint16_t)li, LOWER_NONE);
                if (doc == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                if (text_add(p, rest + 3u, rest_len - 6u, &p->nodes[doc].text_at) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[doc].text_len = (uint16_t)(rest_len - 6u);
                module_doc = doc;
                continue;
            }
            if (owner == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            /* the owner carries at most one doc */
            if (p->nodes[owner].text_at != LOWER_NONE && p->nodes[owner].kind == NODE_DOC) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            /* a construct's doc rides as its HEAD child — stored
             * in the node's doc slot: the emit lays it under the
             * construct. The MVP carries one doc per construct
             * after its head line (struct/def/const) */
            {
                /* the doc node's parent: the owner */
                uint16_t doc = node_add(p, NODE_DOC, (uint16_t)li, owner);
                if (doc == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                if (text_add(p, rest + 3u, rest_len - 6u, &p->nodes[doc].text_at) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[doc].text_len = (uint16_t)(rest_len - 6u);
                p->nodes[owner].doc = doc; /* the construct's doc slot */
            }
            continue;
        }
        if (rest_len >= 2u && spells(rest, 2u, "##")) {
            const uint8_t *payload = rest + 2u;
            size_t payload_len = rest_len - 2u;
            if (payload_len > 0u && payload[0] == (uint8_t)' ') {
                ++payload;
                --payload_len;
            }
            if (open_node != LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT; /* notes inside bodies: outside */
            }
            uint16_t note = node_add(p, NODE_NOTE, (uint16_t)li, LOWER_NONE);
            if (note == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            if (text_add(p, payload, payload_len, &p->nodes[note].text_at) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            p->nodes[note].text_len = (uint16_t)payload_len;
            continue;
        }
        if (rest[0] == (uint8_t)'#') {
            continue; /* presentation */
        }

        /* a head line closes the previous body when it is at module level */
        if (indent == 0u) {
            open_node = LOWER_NONE;
        }

        words_t w;
        words_start(&w, rest, rest_len);
        const uint8_t *word = 0;
        size_t wlen = 0u;
        if (!words_next(&w, &word, &wlen)) {
            continue;
        }

        if (spells(word, wlen, "from") && indent == 0u) {
            if (!words_next(&w, &word, &wlen) || wlen >= LOWER_MAX_PATH) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            const uint8_t *path = word;
            size_t path_len = wlen;
            if (!words_next(&w, &word, &wlen) || !spells(word, wlen, "import")) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            while (words_next(&w, &word, &wlen)) {
                /* a trailing comma hugs the previous name (u16, u32):
                 * strip it — presentation, not grammar */
                if (wlen > 1u && word[wlen - 1u] == (uint8_t)',') {
                    --wlen;
                }
                if (wlen == 0u || !is_alpha(word[0])) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint16_t imp = node_add(p, NODE_IMPORT, (uint16_t)li, LOWER_NONE);
                if (imp == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[imp].name = name_add(p, word, wlen);
                if (p->nodes[imp].name == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                if (text_add(p, path, path_len, &p->nodes[imp].text_at) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[imp].text_len = (uint16_t)path_len;
            }
            continue;
        }

        if (spells(word, wlen, "struct") && indent == 0u) {
            if (!line_ends_colon(rest, rest_len)) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            if (!words_next(&w, &word, &wlen) || words_next(&w, &word, &wlen)) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            /* the head colon may hug the name (struct Packet:) —
             * strip it: presentation, not the name */
            if (wlen > 1u && word[wlen - 1u] == (uint8_t)':') {
                --wlen;
            }
            uint16_t st = node_add(p, NODE_STRUCT, (uint16_t)li, LOWER_NONE);
            if (st == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            p->nodes[st].name = name_add(p, word, wlen);
            if (p->nodes[st].name == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            open_node = st;
            open_kind = NODE_STRUCT;
            body_indent = 1u;
            continue;
        }

        if (spells(word, wlen, "def") && indent == 0u) {
            if (!line_ends_colon(rest, rest_len)) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            uint16_t ret = LOWER_NONE;
            uint16_t name = LOWER_NONE;
            param_t params[LOWER_MAX_PARAMS];
            unsigned nparams = 0u;
            uint64_t recursion = LOWER_NONE;
            /* the head: the raw line after `def ` (the word cursor
             * splits on spaces — the '(' hugging the name stays) */
            {
                size_t def_word_len = wlen; /* == 3 */
                const uint8_t *head = word + def_word_len;
                size_t head_len = rest_len - (size_t)(head - rest);
                if (def_head_parse(p, head, head_len, &ret, &name, params, &nparams, &recursion)
                    != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
            }
            uint16_t def = node_add(p, NODE_DEF, (uint16_t)li, LOWER_NONE);
            if (def == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            p->nodes[def].name = name;
            p->nodes[def].type = ret;
            /* the recursion clause: no clause means NONE (the
             * frame word prints back as `recursion none`) */
            p->nodes[def].value =
                (recursion == LOWER_NONE)
                    ? PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_NONE
                    : recursion;
            p->nodes[def].nparams = (uint8_t)nparams;
            p->nodes[def].body_start = LOWER_NONE;
            p->nodes[def].body_end = LOWER_NONE;
            for (unsigned i = 0u; i < nparams; ++i) {
                uint16_t pn = node_add(p, NODE_DECL, (uint16_t)li, def);
                if (pn == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[pn].type = params[i].type;
                p->nodes[pn].name = params[i].name;
                p->nodes[pn].scalar = LOWER_PARAM_MARK;
            }
            open_node = def;
            open_kind = NODE_DEF;
            body_indent = 1u;
            continue;
        }

        if (spells(word, wlen, "elif")) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ELIF;
        }
        if (spells(word, wlen, "while")) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_WHILE;
        }
        if (spells(word, wlen, "class")) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_CLASS;
        }
        if (spells(word, wlen, "enum")) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ENUM;
        }

        if (open_kind == NODE_STRUCT && indent == body_indent) {
            /* TYPE NAME */
            const uint8_t *type = word;
            size_t tlen = wlen;
            if (!words_next(&w, &word, &wlen) || words_next(&w, &word, &wlen)
                || !is_alpha(word[0])) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            uint16_t fld = node_add(p, NODE_FIELD, (uint16_t)li, open_node);
            if (fld == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            p->nodes[fld].type = name_add(p, type, tlen);
            p->nodes[fld].name = name_add(p, word, wlen);
            if (p->nodes[fld].type == LOWER_NONE || p->nodes[fld].name == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            continue;
        }

        if (open_kind == NODE_DEF && indent >= body_indent) {
            if (spells(word, wlen, "if")) {
                /* the head: COND ':' — the colon may hug the last
                 * word (MTU:); strip it from the working length */
                size_t head_len = rest_len;
                int head_colon = 0;
                if (head_len != 0u && rest[head_len - 1u] == (uint8_t)':') {
                    --head_len;
                    head_colon = 1;
                    while (head_len > 0u && rest[head_len - 1u] == (uint8_t)' ') {
                        --head_len;
                    }
                }
                if (!head_colon) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                words_t cw = w;
                cw.len = head_len; /* the colon-stripped end, line coords */
                uint16_t base = LOWER_NONE;
                uint16_t attr = LOWER_NONE;
                uint16_t rhs = LOWER_NONE;
                uint16_t rhs_attr = LOWER_NONE;
                uint64_t number = 0u;
                int is_number = 0;
                if (expr_side_parse(p, &cw, &base, &attr, &number, &is_number) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                const uint8_t *op = 0;
                size_t oplen = 0u;
                if (!words_next(&cw, &op, &oplen)) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint8_t slot = 0u;
                if (cond_slot_of(op, oplen, &slot) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                if (expr_side_parse(p, &cw, &rhs, &rhs_attr, &number, &is_number) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                if (is_number) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
                }
                /* nothing may follow the right side */
                if (words_next(&cw, &op, &oplen)) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint16_t nd = node_add(p, NODE_IF, (uint16_t)li, open_node);
                if (nd == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[nd].base = base;
                p->nodes[nd].attr = attr;
                p->nodes[nd].rhs = rhs;
                p->nodes[nd].rhs_attr = rhs_attr;
                p->nodes[nd].cond_op = slot;
                p->nodes[nd].body_start = LOWER_NONE;
                p->nodes[nd].body_end = LOWER_NONE;
                continue;
            }
            if (spells(word, wlen, "else")) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
            }
            if (spells(word, wlen, "refuse")) {
                if (!words_next(&w, &word, &wlen) || words_next(&w, &word, &wlen)
                    || !is_alpha(word[0])) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint16_t nd = node_add(p, NODE_REFUSE, (uint16_t)li, open_node);
                if (nd == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[nd].name = name_add(p, word, wlen);
                if (p->nodes[nd].name == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                continue;
            }
            if (spells(word, wlen, "return")) {
                uint16_t base = LOWER_NONE;
                uint16_t attr = LOWER_NONE;
                uint64_t number = 0u;
                int is_number = 0;
                words_t rw = w;
                /* is there an expression word after `return`? */
                size_t probe = rw.at;
                const uint8_t *pw = 0;
                size_t plen = 0u;
                if (words_next(&rw, &pw, &plen)) {
                    /* yes: parse it from its start (rewind) */
                    rw.at = probe;
                    if (expr_side_parse(p, &rw, &base, &attr, &number, &is_number) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    }
                    if (is_number) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
                    }
                    if (words_next(&rw, &word, &wlen)) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    }
                }
                uint16_t nd = node_add(p, NODE_RETURN, (uint16_t)li, open_node);
                if (nd == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[nd].base = base;
                p->nodes[nd].attr = attr;
                continue;
            }

            /* DECL or ASSIGN: the = decides */
            size_t eq_at = 0u;
            int has_eq = 0;
            for (size_t i = 0u; i < rest_len; ++i) {
                if (rest[i] == (uint8_t)'=') {
                    eq_at = i;
                    has_eq = 1;
                    break;
                }
            }
            if (!has_eq) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
            }
            const uint8_t *dot = 0;
            for (size_t i = 0u; i < eq_at; ++i) {
                if (rest[i] == (uint8_t)'.') {
                    dot = rest + i;
                    break;
                }
            }
            if (dot == 0) {
                /* DECL: TYPE NAME = EXPR */
                words_t lw = {rest, eq_at, 0u};
                const uint8_t *type = 0;
                size_t tlen = 0u;
                if (!words_next(&lw, &type, &tlen) || !words_next(&lw, &word, &wlen)) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                if (words_next(&lw, &word, &wlen)) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint16_t nd = node_add(p, NODE_DECL, (uint16_t)li, open_node);
                if (nd == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[nd].type = name_add(p, type, tlen);
                p->nodes[nd].name = name_add(p, word, wlen);
                if (p->nodes[nd].type == LOWER_NONE || p->nodes[nd].name == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
            } else {
                /* ASSIGN: TARGET.ATTR = EXPR */
                uint16_t nd = node_add(p, NODE_ASSIGN, (uint16_t)li, open_node);
                if (nd == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[nd].base = name_add(p, rest, (size_t)(dot - rest));
                if (p->nodes[nd].base == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                size_t after = (size_t)(dot + 1u - rest);
                while (after < eq_at && rest[after] == (uint8_t)' ') {
                    ++after;
                }
                /* strip the trailing spaces before the '=' */
                size_t aend = eq_at;
                while (aend > after && rest[aend - 1u] == (uint8_t)' ') {
                    --aend;
                }
                p->nodes[nd].attr = name_add(p, rest + after, aend - after);
                if (p->nodes[nd].attr == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
            }
            /* the right side (shared) */
            {
                words_t rw = {rest + eq_at + 1u, rest_len - eq_at - 1u, 0u};
                uint16_t rhs = LOWER_NONE;
                uint16_t rhs_attr = LOWER_NONE;
                uint64_t number = 0u;
                int is_number = 0;
                if (expr_side_parse(p, &rw, &rhs, &rhs_attr, &number, &is_number) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                if (is_number) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
                }
                if (words_next(&rw, &word, &wlen)) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                /* the RHS lands on the last statement node */
                {
                    node_t *nd = &p->nodes[p->nnodes - 1u];
                    nd->rhs = rhs;
                    nd->rhs_attr = rhs_attr;
                }
            }
            continue;
        }

        /* module level: TYPE NAME = NUMBER */
        if (indent == 0u && open_node == LOWER_NONE) {
            const uint8_t *type = word;
            size_t tlen = wlen;
            if (!words_next(&w, &word, &wlen) || !is_alpha(word[0])) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
            }
            uint16_t cst = node_add(p, NODE_CONST, (uint16_t)li, LOWER_NONE);
            if (cst == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            p->nodes[cst].type = name_add(p, type, tlen);
            p->nodes[cst].name = name_add(p, word, wlen);
            if (p->nodes[cst].type == LOWER_NONE || p->nodes[cst].name == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            if (!words_next(&w, &word, &wlen) || wlen != 1u || word[0] != (uint8_t)'=') {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            if (!words_next(&w, &word, &wlen)
                || number_of(word, wlen, &p->nodes[cst].value) != 0
                || words_next(&w, &word, &wlen)) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            continue;
        }

        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
    }

    /* the body ranges */
    for (uint16_t i = 0u; i < p->nnodes; ++i) {
        node_t *n = &p->nodes[i];
        if (n->kind == NODE_STRUCT || n->kind == NODE_DEF) {
            uint16_t first = LOWER_NONE;
            uint16_t last = LOWER_NONE;
            for (uint16_t j = (uint16_t)(i + 1u); j < p->nnodes; ++j) {
                node_t *m = &p->nodes[j];
                if (m->parent != i) {
                    if (first != LOWER_NONE) {
                        break;
                    }
                    continue;
                }
                if (n->kind == NODE_DEF && m->kind == NODE_DECL && m->scalar == LOWER_PARAM_MARK) {
                    continue; /* the params are not statements */
                }
                if (first == LOWER_NONE) {
                    first = j;
                }
                last = (uint16_t)(j + 1u);
            }
            n->body_start = first;
            n->body_end = last;
        }
    }
    /* the if blocks: the statements after an IF, until the next
     * non-statement node of the same def */
    for (uint16_t i = 0u; i < p->nnodes; ++i) {
        node_t *n = &p->nodes[i];
        if (n->kind != NODE_IF) {
            continue;
        }
        uint16_t first = LOWER_NONE;
        uint16_t last = LOWER_NONE;
        for (uint16_t j = (uint16_t)(i + 1u); j < p->nnodes; ++j) {
            node_t *m = &p->nodes[j];
            if (m->parent != n->parent) {
                if (first != LOWER_NONE) {
                    break;
                }
                continue;
            }
            if (m->line <= n->line) {
                continue;
            }
            if (m->kind == NODE_IF) {
                break;
            }
            if (first == LOWER_NONE) {
                first = j;
            }
            last = (uint16_t)(j + 1u);
        }
        n->body_start = first;
        n->body_end = last;
    }
    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NONE;
}

/* ------------------------------------------------------------------ */
/* the build                                                           */
/* ------------------------------------------------------------------ */

/* the ring state of a parent's bag, read once */
typedef struct {
    uint64_t head;
    uint64_t count;
} bag_t;

typedef struct {
    uint8_t *band;
    size_t band_len;
    size_t *io_frontier;
    parse_t *p;
    uint64_t module_id;
    size_t module_off;
    uint64_t refuse;
    uint64_t nobjects;
    /* the module's bag ring state */
    bag_t mod_bag;
} build_t;

/* the root's pair append (edition.make's law: what lands must
 * resolve immediately) */
static int pair_append(build_t *b, uint64_t id, size_t off) {
    pymergetic_rxf_intrinsic_core_layout_t root;
    if (pymergetic_rxf_intrinsic_core_layout_read(b->band, &root) != 0) {
        return -1;
    }
    uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u);
    if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u
        || (c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE) == 0u) {
        return -1;
    }
    uint64_t count = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            b->band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, &count
        )
        != 0) {
        return -1;
    }
    uint64_t size = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            b->band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, &size
        )
        != 0) {
        return -1;
    }
    if (count >= size) {
        return -1;
    }
    size_t pair = root.payload_off + 16u * (size_t)count;
    if (pair + 16u > root.total_len) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_word_write(b->band + pair, 8u, id);
    pymergetic_rxf_intrinsic_core_word_write(b->band + pair + 8u, 8u, (uint64_t)off);
    return pymergetic_rxf_intrinsic_core_word_set(
        b->band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, count + 1u
    );
}

static int id_mint(build_t *b, uint64_t *out_id) {
    return pymergetic_rxf_intrinsic_index_mint(b->band, b->band_len, out_id);
}

/* lay one object: make into the buffer, band.write, the pair.
 * Answers the offset; the spec must carry identity.me. */
static int obj_lay(build_t *b, pymergetic_rxf_intrinsic_core_make_t *spec, size_t *out_off) {
    static uint8_t buf[2048];
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(spec, &obj_len) != 0) {
        return -1;
    }
    if (obj_len > sizeof(buf)) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(spec, buf, sizeof(buf)) != 0) {
        return -1;
    }
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(
            b->band, b->band_len, b->io_frontier, buf, obj_len, &off
        )
        != 0) {
        return -1;
    }
    uint64_t id = 0u;
    {
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (pymergetic_rxf_intrinsic_core_layout_read(buf, &lay) != 0) {
            return -1;
        }
        size_t place = 0u;
        if (pymergetic_rxf_intrinsic_core_word_place(
                &lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
            )
            != 0) {
            return -1;
        }
        id = pymergetic_rxf_intrinsic_core_word_read(buf + place, 8u);
    }
    if (pair_append(b, id, off) != 0) {
        return -1;
    }
    ++b->nobjects;
    *out_off = off;
    return 0;
}

/* the type.face ID of an object: the 8-byte prefix field (the
 * layout's type_face is only the IS-SET flag — object/index.md) */
static int type_face_of(const uint8_t *band, size_t obj_off, uint64_t *out_id) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + obj_off, &lay) != 0) {
        return -1;
    }
    if (lay.type_face == 0u) {
        return -1; /* the object carries no type.face */
    }
    *out_id = pymergetic_rxf_intrinsic_core_word_read(band + obj_off + lay.header_len, 8u);
    return 0;
}

static void len_empty(pymergetic_rxf_intrinsic_core_make_len_t *len) {
    len->type_face = 0u;
    len->type_impl = 0u;
    len->face_is_set = 0u;
    len->impl_is_set = 0u;
    len->size_short = 0u;
    len->size_long = 0u;
    len->payload_short = 0u;
    len->payload_long = 0u;
    len->trash_short = 0u;
    len->trash_long = 0u;
    len->name_len_is_set = 0u;
    len->payload = 0;
    len->payload_bytes = 0u;
    len->name = 0;
    len->name_bytes = 0u;
    len->trash_bytes = 0u;
}



static int bag_read(build_t *b, size_t parent_off, bag_t *out) {
    uint64_t head = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            b->band + parent_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &head
        )
        != 0) {
        return -1;
    }
    uint64_t count = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            b->band + parent_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
        )
        != 0) {
        return -1;
    }
    out->head = head;
    out->count = count;
    return 0;
}

/* splice a child into the parent's bag ring. The child laid with
 * prev = the CURRENT tail (or itself when empty) and next = the
 * head; the splice rewrites the tail's next, the head's prev and
 * the parent's head/count. */
static int bag_splice(
    build_t *b, size_t parent_off, uint64_t child_id, uint64_t child_off, bag_t *io_bag
) {
    uint64_t head = io_bag->head;
    uint64_t count = io_bag->count;
    if (count == 0u) {
        /* the empty ring: the child closes on itself */
        head = child_id;
        if (pymergetic_rxf_intrinsic_core_word_set(
                b->band + parent_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, child_id
            )
            != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_set(
                b->band + parent_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 1u
            )
            != 0) {
            return -1;
        }
        /* self-close the child's ring words */
        if (pymergetic_rxf_intrinsic_core_word_set(
                b->band + child_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, child_id
            )
            != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_set(
                b->band + child_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, child_id
            )
            != 0) {
            return -1;
        }
        io_bag->head = head;
        io_bag->count = 1u;
        return 0;
    }
    /* the closed ring: tail = head.prev */
    uint64_t tail = 0u;
    size_t head_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(b->band, b->band_len, head, &head_off) != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_get(
            b->band + head_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, &tail
        )
        != 0) {
        return -1;
    }
    /* tail.next = child; head.prev = child; the child's own words
     * already carry prev=tail, next=head */
    size_t tail_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(b->band, b->band_len, tail, &tail_off) != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            b->band + tail_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, child_id
        )
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            b->band + head_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, child_id
        )
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            b->band + parent_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, count + 1u
        )
        != 0) {
        return -1;
    }
    io_bag->count = count + 1u;
    return 0;
}

/* one child object's words: me, prev, next, parent + the caller's
 * extra words. io_bag carries the parent's ring state; the child
 * lays with prev = the tail (or itself), next = the head. */
static int child_lay(
    build_t *b, size_t parent_off, uint64_t parent_id, bag_t *io_bag, uint64_t minted_id,
    const char *name, uint64_t type_face, const uint8_t *payload, size_t payload_bytes,
    const pymergetic_rxf_intrinsic_core_make_word_t *extra, unsigned nextra, uint64_t *out_id,
    size_t *out_off
) {
    /* minted_id 0: mint a fresh id; else lay under the caller's
     * pre-minted id (the Face-before-children law) */
    uint64_t id = minted_id;
    if (id == 0u) {
        if (id_mint(b, &id) != 0) {
            return -1;
        }
    }
    uint64_t prev = id;
    uint64_t next = id;
    if (io_bag->count != 0u) {
        /* tail = head.prev */
        size_t head_off = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(b->band, b->band_len, io_bag->head, &head_off)
            != 0) {
            return -1;
        }
        uint64_t tail = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                b->band + head_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, &tail
            )
            != 0) {
            return -1;
        }
        prev = tail;
        next = io_bag->head;
    }
    pymergetic_rxf_intrinsic_core_make_t spec;
    len_empty(&spec.len);
    if (name != 0) {
        spec.len.name_len_is_set = 1u;
        spec.len.name = (const uint8_t *)name;
        spec.len.name_bytes = c_strlen(name);
    }
    if (type_face != 0u) {
        spec.len.face_is_set = 1u;
        spec.len.type_face = type_face;
    }
    unsigned w = 0u;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    spec.words[w].value = id;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV;
    spec.words[w].value = prev;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT;
    spec.words[w].value = next;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
    spec.words[w].value = parent_id;
    ++w;
    for (unsigned i = 0u; i < nextra; ++i) {
        if (w >= PYMERGETIC_RXF_INTRINSIC_CORE_MAKE_MAX_WORDS) {
            return -1;
        }
        spec.words[w++] = extra[i];
    }
    spec.nwords = w;
    spec.pairs = 0;
    spec.pairs_bytes = 0u;
    if (payload != 0 && payload_bytes != 0u) {
        spec.len.payload = payload;
        spec.len.payload_bytes = payload_bytes;
        if (payload_bytes < 256u) {
            spec.len.payload_short = 1u;
        } else {
            spec.len.payload_long = 1u;
        }
    }
    size_t off = 0u;
    if (obj_lay(b, &spec, &off) != 0) {
        return -1;
    }
    if (parent_off != 0u || parent_id == b->module_id) {
        if (bag_splice(b, parent_off, id, off, io_bag) != 0) {
            return -1;
        }
    }
    *out_id = id;
    *out_off = off;
    return 0;
}

/* ------------------------------------------------------------------ */
/* the symbol table of one def                                        */
/* ------------------------------------------------------------------ */

typedef struct {
    uint16_t name;    /* the spelling index */
    uint64_t obj_id;  /* the frame object's id */
    uint16_t field;   /* the field spelling index when a typed local */
    uint64_t field_obj; /* the field object's id (0: none) */
} sym_t;

static int sym_find(sym_t *syms, unsigned n, uint16_t name, uint64_t *out_obj) {
    for (unsigned i = 0u; i < n; ++i) {
        if (syms[i].name == name) {
            *out_obj = syms[i].obj_id;
            return 0;
        }
    }
    return -1;
}

static int sym_add(sym_t *syms, unsigned *n, uint16_t name, uint64_t obj_id) {
    if (*n >= LOWER_MAX_LOCALS) {
        return -1;
    }
    syms[*n].name = name;
    syms[*n].obj_id = obj_id;
    syms[*n].field = LOWER_NONE;
    syms[*n].field_obj = 0u;
    ++*n;
    return 0;
}

/* the stream builder */
typedef struct {
    uint64_t words[LOWER_MAX_STREAM];
    size_t n;
    int ok;
    uint16_t op_slots; /* the operator slots the stream uses (a
                        * bitmask: bit s = slot s) — lower lays the
                        * alias pairs on the composed Impl from it */
} stream_t;

static void st(stream_t *s, uint64_t w) {
    if (s->n >= LOWER_MAX_STREAM) {
        s->ok = 0;
        return;
    }
    s->words[s->n++] = w;
}

/* a call step whose target rides: a SLOT target (lower.h — the
 * operator slots, 0..15) marks its bit on the stream — the Impl
 * lays the (slot, op-door Impl id) alias pairs from the marks */
static void st_mark_slot(stream_t *s, uint64_t target) {
    if (target <= 15u) {
        s->op_slots |= (uint16_t)(1u << target);
    }
}

static void st_call2(stream_t *s, uint64_t target, uint64_t a0, uint64_t a1, uint64_t result) {
    /* argc = 2: the base and the field object */
    st_mark_slot(s, target);
    st(s, PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL);
    st(s, target);
    st(s, 2u);
    st(s, a0);
    st(s, a1);
    st(s, result);
}

static void st_call3(
    stream_t *s, uint64_t target, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t result
) {
    /* argc = 3: the base, the field object, the value */
    st_mark_slot(s, target);
    st(s, PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL);
    st(s, target);
    st(s, 3u);
    st(s, a0);
    st(s, a1);
    st(s, a2);
    st(s, result);
}

static void st_call1(stream_t *s, uint64_t target, uint64_t a0, uint64_t result) {
    st_mark_slot(s, target);
    st(s, PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL);
    st(s, target);
    st(s, 1u);
    st(s, a0);
    st(s, result);
}

static void st_branch(stream_t *s, uint64_t cond, uint64_t then_idx, uint64_t else_idx) {
    st(s, PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH);
    st(s, cond);
    st(s, then_idx);
    st(s, else_idx);
}

static void st_return(stream_t *s) {
    st(s, PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN);
}

/* ------------------------------------------------------------------ */
/* the def lowering                                                    */
/* ------------------------------------------------------------------ */

/* the fields of the struct, collected for the symbol resolution */
typedef struct {
    uint16_t name;      /* the field spelling index */
    uint64_t field_obj; /* the field object's id */
    uint64_t type_face; /* the scalar Face id */
    uint8_t width;      /* the scalar width */
    uint64_t offset;    /* the byte offset in an instance */
} fieldref_t;

/* the frame objects of one def: mint order = lay order */
typedef struct {
    uint64_t id;
    size_t off;
    uint16_t name;     /* the spelling index */
    uint8_t is_param;  /* 1: a parameter object */
} frame_t;

/* lower one def: the Face, the Impl, the frame objects, the
 * stream. Answers the refuse word or 0. */
/* the module-level symbol resolution callback ctx */
typedef struct {
    build_t *b;
    parse_t *p;
    uint64_t const_ids[LOWER_MAX_SYMBOLS]; /* the const object ids by name idx */
    uint64_t refuse_words[LOWER_MAX_SYMBOLS]; /* laid refuse word objects */
    int has_const[LOWER_MAX_SYMBOLS];
    int has_word[LOWER_MAX_SYMBOLS];
    uint64_t struct_face;
    uint64_t struct_impl;
    fieldref_t fields[LOWER_MAX_FIELDS]; /* the struct's fields, stable storage */
    unsigned nfields;
} mod_ctx_t;

/* the refuse-word auto-lay: a `refuse WORD` whose WORD the module
 * does not declare lowers the word as a NAMED VALUE OBJECT under
 * the module (language.md — the naming law: the refusal word is a
 * CamelCase named value object). The word's payload is the word's
 * own name index + 1 — a non-0 marker distinct per word (the honest
 * value a later round replaces with a registered refusal code). */
static uint64_t refuse_word_lay(void *import_ctx, uint16_t name_idx) {
    mod_ctx_t *m = (mod_ctx_t *)import_ctx;
    build_t *b = m->b;
    parse_t *p = m->p;
    if (name_idx >= LOWER_MAX_SYMBOLS) {
        return 0u;
    }
    if (m->has_const[name_idx]) {
        return m->const_ids[name_idx];
    }
    if (m->has_word[name_idx]) {
        return m->refuse_words[name_idx];
    }
    uint64_t word = (uint64_t)name_idx + 1u;
    uint64_t id = 0u;
    size_t off = 0u;
    if (child_lay(
            b, b->module_off, b->module_id, &b->mod_bag, 0u, p->names[name_idx], 0u,
            (const uint8_t *)&word, 8u, 0, 0u, &id, &off
        )
        != 0) {
        return 0u;
    }
    m->refuse_words[name_idx] = id;
    m->has_word[name_idx] = 1;
    return id;
}

static uint64_t def_lower(
    build_t *b, parse_t *p, uint16_t def, uint64_t module_face_hint, fieldref_t *fields,
    unsigned nfields, uint64_t import_face_of(uint16_t name_idx, void *ctx), void *import_ctx,
    pymergetic_rxf_intrinsic_flow_lowered_t *out
) {
    node_t *d = &p->nodes[def];
    (void)module_face_hint;

    /* ---- the id family: Face, Impl, and the frame objects ---- */
    uint64_t face_id = 0u;
    if (id_mint(b, &face_id) != 0) {
        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
    }
    uint64_t impl_id = 0u;
    if (id_mint(b, &impl_id) != 0) {
        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
    }

    /* the params: the DECL children with the param mark */
    frame_t frames[LOWER_MAX_LOCALS];
    unsigned nframes = 0u;
    unsigned nparams = 0u;

    /* ---- the stream (built before the Impl lays: the payload) ---- */
    stream_t s = {{0u}, 0u, 1, 0u};
    sym_t syms[LOWER_MAX_LOCALS];
    unsigned nsyms = 0u;

    /* the reserved frame objects: recursion, status, then the
     * params, then the body's locals — the ids mint NOW so the
     * stream can name them, the objects LAY under the Impl after
     * it exists (the children need the Impl's id for their link
     * words). The honest order: mint all frame ids first, build
     * the stream against them, lay the Face+Impl+frames. */
    uint64_t rec_id = 0u;
    uint64_t status_id = 0u;
    if (id_mint(b, &rec_id) != 0 || id_mint(b, &status_id) != 0) {
        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
    }
    /* the two reserved frames carry their reserved names (lower.h —
     * the convention objects; the print round reads them back) */
    frames[nframes].id = rec_id;
    frames[nframes].off = 0u;
    frames[nframes].name = name_add(p, (const uint8_t *)"recursion", 9u);
    frames[nframes].is_param = 0u;
    ++nframes;
    frames[nframes].id = status_id;
    frames[nframes].off = 0u;
    frames[nframes].name = name_add(p, (const uint8_t *)"status", 6u);
    frames[nframes].is_param = 0u;
    ++nframes;

    /* the params mint their ids */
    for (uint16_t j = (uint16_t)(def + 1u); j < p->nnodes; ++j) {
        node_t *m = &p->nodes[j];
        if (m->parent != def || m->kind != NODE_DECL || m->scalar != LOWER_PARAM_MARK) {
            continue;
        }
        if (nparams >= LOWER_MAX_PARAMS || nframes >= LOWER_MAX_LOCALS) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
        }
        uint64_t pid = 0u;
        if (id_mint(b, &pid) != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
        }
        frames[nframes].id = pid;
        frames[nframes].off = 0u;
        frames[nframes].name = m->name;
        frames[nframes].is_param = 1u;
        ++nframes;
        ++nparams;
        if (sym_add(syms, &nsyms, m->name, pid) != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
        }
    }

    /* the body walk: locals mint ids as declared; temps mint as
     * needed; the stream builds */
    uint64_t last_word_obj = rec_id; /* the return answer object: the status */

    /* the statement walk needs the block structure: the IF nodes
     * own their statements until the next IF of the same def */
    for (uint16_t j = d->body_start; j != LOWER_NONE && j < d->body_end && j < p->nnodes; ++j) {
        if (j >= p->nnodes) {
            break;
        }
        node_t *m = &p->nodes[j];
        if (m->parent != def) {
            continue;
        }
        switch (m->kind) {
        case NODE_DECL: {
            /* a local: TYPE NAME = EXPR — the frame object mints,
             * the stream field.gets the RHS into it */
            if (nframes >= LOWER_MAX_LOCALS) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            uint64_t lid = 0u;
            if (id_mint(b, &lid) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
            }
            frames[nframes].id = lid;
            frames[nframes].off = 0u;
            frames[nframes].name = m->name;
            frames[nframes].is_param = 0u;
            ++nframes;
            if (sym_add(syms, &nsyms, m->name, lid) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            /* u32 tmp = self.src: field.get(self, src) -> tmp */
            if (m->rhs == LOWER_NONE || m->rhs_attr == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
            }
            uint64_t base_obj = 0u;
            if (sym_find(syms, nsyms, m->rhs, &base_obj) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            uint64_t field_obj = 0u;
            int found = 0;
            for (unsigned fi = 0u; fi < nfields; ++fi) {
                if (fields[fi].name == m->rhs_attr) {
                    field_obj = fields[fi].field_obj;
                    found = 1;
                    break;
                }
            }
            if (!found) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            st_call2(
                &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET, base_obj, field_obj, lid
            );
            break;
        }
        case NODE_ASSIGN: {
            /* TARGET.ATTR = EXPR — EXPR: NAME.attr or NAME */
            if (m->attr == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
            }
            uint64_t base_obj = 0u;
            if (sym_find(syms, nsyms, m->base, &base_obj) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            uint64_t field_obj = 0u;
            int found = 0;
            for (unsigned fi = 0u; fi < nfields; ++fi) {
                if (fields[fi].name == m->attr) {
                    field_obj = fields[fi].field_obj;
                    found = 1;
                    break;
                }
            }
            if (!found) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            /* the value: RHS is NAME.attr (a field.get into a temp)
             * or a bare NAME (a value.copy into a temp) */
            uint64_t value_obj = 0u;
            if (m->rhs == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
            }
            if (m->rhs_attr != LOWER_NONE) {
                uint64_t rhs_base = 0u;
                if (sym_find(syms, nsyms, m->rhs, &rhs_base) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                }
                uint64_t rhs_field = 0u;
                int rfound = 0;
                for (unsigned fi = 0u; fi < nfields; ++fi) {
                    if (fields[fi].name == m->rhs_attr) {
                        rhs_field = fields[fi].field_obj;
                        rfound = 1;
                        break;
                    }
                }
                if (!rfound) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                }
                uint64_t temp_id = 0u;
                if (nframes >= LOWER_MAX_LOCALS) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                if (id_mint(b, &temp_id) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                }
                frames[nframes].id = temp_id;
                frames[nframes].off = 0u;
                frames[nframes].name = LOWER_NONE;
                frames[nframes].is_param = 0u;
                ++nframes;
                st_call2(
                    &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET, rhs_base, rhs_field,
                    temp_id
                );
                value_obj = temp_id;
            } else {
                uint64_t rhs_obj = 0u;
                if (sym_find(syms, nsyms, m->rhs, &rhs_obj) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                }
                value_obj = rhs_obj;
            }
            st_call3(
                &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET, base_obj, field_obj,
                value_obj, status_id /* the answer word lands in the status */
            );
            break;
        }
        case NODE_IF: {
            /* if BASE.ATTR OP RHS: block — the branch reads a
             * condition temp; the block's statements emit under
             * the branch */
            if (m->attr == LOWER_NONE || m->rhs == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
            }
            uint64_t base_obj = 0u;
            if (sym_find(syms, nsyms, m->base, &base_obj) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            uint64_t field_obj = 0u;
            int found = 0;
            for (unsigned fi = 0u; fi < nfields; ++fi) {
                if (fields[fi].name == m->attr) {
                    field_obj = fields[fi].field_obj;
                    found = 1;
                    break;
                }
            }
            if (!found) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            /* the left temp: field.get(BASE, ATTR) -> temp */
            uint64_t left_id = 0u;
            if (nframes >= LOWER_MAX_LOCALS) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            if (id_mint(b, &left_id) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
            }
            frames[nframes].id = left_id;
            frames[nframes].off = 0u;
            frames[nframes].name = LOWER_NONE;
            frames[nframes].is_param = 0u;
            ++nframes;
            st_call2(
                &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET, base_obj, field_obj,
                left_id
            );

            /* the right temp: the RHS — a const (MTU) or a field
             * read or a bare name */
            uint64_t right_id = 0u;
            if (nframes >= LOWER_MAX_LOCALS) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            if (id_mint(b, &right_id) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
            }
            frames[nframes].id = right_id;
            frames[nframes].off = 0u;
            frames[nframes].name = LOWER_NONE;
            frames[nframes].is_param = 0u;
            ++nframes;
            if (m->rhs_attr != LOWER_NONE) {
                uint64_t rhs_base = 0u;
                if (sym_find(syms, nsyms, m->rhs, &rhs_base) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                }
                uint64_t rhs_field = 0u;
                int rfound = 0;
                for (unsigned fi = 0u; fi < nfields; ++fi) {
                    if (fields[fi].name == m->rhs_attr) {
                        rhs_field = fields[fi].field_obj;
                        rfound = 1;
                        break;
                    }
                }
                if (!rfound) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                }
                st_call2(
                    &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET, rhs_base, rhs_field,
                    right_id
                );
            } else {
                /* a bare name: a const or a param/local — a
                 * value.copy into the temp */
                uint64_t rhs_obj = 0u;
                if (sym_find(syms, nsyms, m->rhs, &rhs_obj) != 0) {
                    /* a const: resolve through the module's
                     * imports/consts — the callback answers */
                    uint64_t cid = import_face_of(m->rhs, import_ctx);
                    if (cid == 0u) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                    }
                    rhs_obj = cid;
                }
                st_call1(
                    &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY, rhs_obj, right_id
                );
            }

            /* the condition temp: word.gt(left, right) -> cond */
            uint64_t cond_id = 0u;
            if (nframes >= LOWER_MAX_LOCALS) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            if (id_mint(b, &cond_id) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
            }
            frames[nframes].id = cond_id;
            frames[nframes].off = 0u;
            frames[nframes].name = LOWER_NONE;
            frames[nframes].is_param = 0u;
            ++nframes;
            st_call3(
                &s, (uint64_t)m->cond_op, left_id, right_id, status_id, cond_id
            );

            /* the branch: then = the block, else = past it */
            size_t branch_at = s.n;
            st_branch(&s, cond_id, 0u, 0u); /* the indices patch below */
            size_t block_start = s.n;

            /* the block statements — k rides outside the loop so
             * the outer loop can resume where the block consumed */
            uint16_t k = m->body_start;
            for (; k != LOWER_NONE && k < m->body_end && k < p->nnodes; ++k) {
                node_t *stn = &p->nodes[k];
                if (stn->parent != def || stn->line <= m->line) {
                    continue;
                }
                if (stn->kind == NODE_REFUSE) {
                    /* refuse WORD: a value.copy of the word's
                     * object into the status, then RETURN — the
                     * run ends refused (the status word names it).
                     * An undeclared word AUTO-LAYS as a named value
                     * object under the module (the naming law) */
                    uint64_t word_obj = import_face_of(stn->name, import_ctx);
                    if (word_obj == 0u) {
                        word_obj = refuse_word_lay(import_ctx, stn->name);
                    }
                    if (word_obj == 0u) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                    }
                    st_call1(
                        &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY, word_obj,
                        status_id
                    );
                    st_return(&s);
                    /* the refuse consumed this statement; the loop
                     * breaks WITH k at the refuse — the outer loop
                     * resumes at the next block statement (the
                     * return after the refuse emits: the else
                     * path's answer) */
                    break;
                }
                if (stn->kind == NODE_RETURN) {
                    /* return EXPR: field.get into the status (the
                     * run's answer word) or value.copy of a bare
                     * name, then RETURN */
                    if (stn->base != LOWER_NONE && stn->attr != LOWER_NONE) {
                        uint64_t base_obj2 = 0u;
                        if (sym_find(syms, nsyms, stn->base, &base_obj2) != 0) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                        }
                        uint64_t field_obj2 = 0u;
                        int f2 = 0;
                        for (unsigned fi = 0u; fi < nfields; ++fi) {
                            if (fields[fi].name == stn->attr) {
                                field_obj2 = fields[fi].field_obj;
                                f2 = 1;
                                break;
                            }
                        }
                        if (!f2) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                        }
                        st_call2(
                            &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET, base_obj2,
                            field_obj2, status_id
                        );
                    } else if (stn->base != LOWER_NONE) {
                        uint64_t base_obj2 = 0u;
                        if (sym_find(syms, nsyms, stn->base, &base_obj2) != 0) {
                            uint64_t cid = import_face_of(stn->base, import_ctx);
                            if (cid == 0u) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                            }
                            base_obj2 = cid;
                        }
                        st_call1(
                            &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY, base_obj2,
                            status_id
                        );
                    }
                    st_return(&s);
                    last_word_obj = status_id;
                    k = (uint16_t)(m->body_end == LOWER_NONE ? p->nnodes : m->body_end);
                    break;
                }
                /* a plain assignment inside the block */
                if (stn->kind == NODE_ASSIGN || stn->kind == NODE_DECL) {
                    /* re-emit as the body walk does — the MVP
                     * subset carries one assignment shape; nested
                     * blocks beyond the refuse/return tail refuse */
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
                }
            }
            /* the branch patch: then = block_start, else = s.n
             * (the code after the block: the implicit return) */
            s.words[branch_at + 2u] = (uint64_t)block_start;
            s.words[branch_at + 3u] = (uint64_t)s.n;
            /* the block's consumed statements (up to k) are
             * SKIPPED by the outer loop: it resumes at the first
             * UNCONSUMED block statement (the return after the
             * refuse still emits — the else path's answer) */
            j = k;
            break;
        }
        case NODE_REFUSE: {
            /* a refuse at the body's top level (no if): the same
             * law as inside the block — an undeclared word auto-lays */
            uint64_t word_obj = import_face_of(m->name, import_ctx);
            if (word_obj == 0u) {
                word_obj = refuse_word_lay(import_ctx, m->name);
            }
            if (word_obj == 0u) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            st_call1(
                &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY, word_obj, status_id
            );
            st_return(&s);
            break;
        }
        case NODE_RETURN: {
            if (m->base != LOWER_NONE && m->attr != LOWER_NONE) {
                uint64_t base_obj2 = 0u;
                if (sym_find(syms, nsyms, m->base, &base_obj2) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                }
                uint64_t field_obj2 = 0u;
                int f2 = 0;
                for (unsigned fi = 0u; fi < nfields; ++fi) {
                    if (fields[fi].name == m->attr) {
                        field_obj2 = fields[fi].field_obj;
                        f2 = 1;
                        break;
                    }
                }
                if (!f2) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                }
                st_call2(
                    &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET, base_obj2, field_obj2,
                    status_id
                );
            } else if (m->base != LOWER_NONE) {
                uint64_t base_obj2 = 0u;
                if (sym_find(syms, nsyms, m->base, &base_obj2) != 0) {
                    uint64_t cid = import_face_of(m->base, import_ctx);
                    if (cid == 0u) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                    }
                    base_obj2 = cid;
                }
                st_call1(
                    &s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY, base_obj2, status_id
                );
            }
            st_return(&s);
            last_word_obj = status_id;
            break;
        }
        default:
            break;
        }
        if (!s.ok) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
        }
    }
    /* a stream that never returned: the implicit return (the
     * run's law) — add it so the last step is a return */
    if (s.n == 0u || s.words[s.n - 1u] != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN) {
        st_return(&s);
    }
    (void)last_word_obj;

    /* ---- the Face (a module child: the item words ride) ---- */
    {
        pymergetic_rxf_intrinsic_core_make_word_t extra[3];
        extra[0].caps_k = 4u;
        extra[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD;
        extra[0].value = impl_id;
        extra[1].caps_k = 4u;
        extra[1].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT;
        extra[1].value = 1u;
        extra[2].caps_k = 4u;
        extra[2].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT;
        extra[2].value = impl_id;
        uint64_t fid = 0u;
        size_t foff = 0u;
        if (child_lay(
                b, b->module_off, b->module_id, &b->mod_bag, face_id, p->names[d->name],
                0u, 0, 0u, extra, 3u, &fid, &foff
            )
            != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
        }
        if (out->first_fn_face_id == 0u) {
            out->first_fn_face_id = face_id;
            out->first_fn_impl_id = impl_id;
        }
    }

    /* ---- the Impl: the stream as the payload ---- */
    size_t impl_off = 0u;
    {
        pymergetic_rxf_intrinsic_core_make_t spec;
        len_empty(&spec.len);
        spec.len.payload = (const uint8_t *)s.words;
        spec.len.payload_bytes = s.n * 8u;
        spec.len.payload_long = 1u;
        unsigned w = 0u;
        spec.words[w].caps_k = 2u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
        spec.words[w].value = impl_id;
        ++w;
        spec.words[w].caps_k = 3u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
        spec.words[w].value = face_id; /* the tree law: the Impl hangs under its Face */
        ++w;
        spec.words[w].caps_k = 3u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
        spec.words[w].value = 0u; /* the frame objects splice in below */
        ++w;
        spec.words[w].caps_k = 3u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT;
        spec.words[w].value = 0u;
        ++w;
        spec.words[w].caps_k = 3u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT;
        spec.words[w].value = 0u;
        ++w;
        spec.words[w].caps_k = 3u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT;
        spec.words[w].value = 0u;
        ++w;
        spec.words[w].caps_k = 4u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV;
        spec.words[w].value = impl_id;
        ++w;
        spec.words[w].caps_k = 4u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT;
        spec.words[w].value = impl_id;
        ++w;
        spec.words[w].caps_k = 4u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND;
        spec.words[w].value = face_id;
        ++w;
        /* hold.inst.count carries the PARAM count (the print
         * round's marker: the frames after the reserved pair, up
         * to this many, are the def's parameters — the run-ring
         * word is unused on a composed Impl, and the convention
         * rides the band: the reader sees which frames bind the
         * argv) */
        spec.words[w].caps_k = 4u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT;
        spec.words[w].value = nparams;
        ++w;
        spec.nwords = w;
        spec.pairs = 0;
        spec.pairs_bytes = 0u;
        /* THE ALIAS PAIRS (round 15 — code.md's alias-table law,
         * laid on the composed Impl): every operator slot the
         * stream uses resolves to the op cluster's door Impl
         * through the band's tree — find walks
         * pymergetic.rxf.intrinsic.op.<door>, the Face's
         * version.face.current names its live Impl, the pair
         * carries (slot, Impl id). The runner reads the pairs
         * and calls the door's binary; a re-point (edition.make
         * + a current move on the door's Face) changes the
         * answer with the stream bytes unchanged. A door the
         * tree does not hold refuses the lowering: the alias law
         * is "every slot names exactly one Impl" — a missing
         * door is a band the text cannot run on. */
        uint8_t alias_pairs[16u * 16u];
        size_t alias_bytes = 0u;
        unsigned nalias = 0u;
        for (unsigned sl = 0u; sl < 16u; ++sl) {
            if ((s.op_slots & (uint16_t)(1u << sl)) == 0u) {
                continue; /* the stream does not use this slot */
            }
            const char *door = pymergetic_rxf_intrinsic_op_name_of((uint64_t)sl);
            if (door == 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            /* the door's Face through the tree: the op cluster's
             * path names it (find — the same door the import
             * resolution uses) */
            char path[128];
            size_t at = 0u;
            {
                const char *prefix = "pymergetic.rxf.intrinsic.op.";
                for (size_t i = 0u; prefix[i] != '\0'; ++i) {
                    path[at++] = prefix[i];
                }
                for (size_t i = 0u; door[i] != '\0'; ++i) {
                    path[at++] = door[i];
                }
                path[at] = '\0';
            }
            size_t face_off = 0u;
            if (pymergetic_rxf_intrinsic_core_find(
                    b->band, b->band_len, (const uint8_t *)path, at, &face_off
                )
                != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            /* the Face's current Impl (code.md — Run: the live
             * bind of the pair target) */
            pymergetic_rxf_intrinsic_core_layout_t face;
            if (pymergetic_rxf_intrinsic_core_layout_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(b->band, face_off), &face
                )
                != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
            }
            uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
            if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) == 0u) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            size_t place = 0u;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &face, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place
                )
                != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
            }
            uint64_t door_impl = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(b->band, face_off + place), 8u
            );
            /* the pair: (slot, Impl id) after the last word */
            pymergetic_rxf_intrinsic_core_word_write(
                alias_pairs + alias_bytes, 8u, (uint64_t)sl
            );
            alias_bytes += 8u;
            pymergetic_rxf_intrinsic_core_word_write(
                alias_pairs + alias_bytes, 8u, door_impl
            );
            alias_bytes += 8u;
            ++nalias;
        }
        if (nalias != 0u) {
            /* code.alias.count: the word rides the spec, the
             * pairs ride the pair list (bit-map.md — after the
             * last word, in bit order) */
            spec.words[w].caps_k = 7u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT;
            spec.words[w].value = (uint64_t)nalias;
            spec.nwords = ++w;
            spec.pairs = alias_pairs;
            spec.pairs_bytes = alias_bytes;
        }
        if (obj_lay(b, &spec, &impl_off) != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
        }
    }

    /* ---- the frame objects under the Impl ---- */
    {
        bag_t ibag;
        ibag.head = 0u;
        ibag.count = 0u;
        for (unsigned i = 0u; i < nframes; ++i) {
            const char *nm = (frames[i].name != LOWER_NONE) ? p->names[frames[i].name] : 0;
            uint64_t fid = 0u;
            size_t foff = 0u;
            uint64_t word = 0u;
            if (i == 0u) {
                word = d->value; /* the recursion clause word */
            }
            const uint8_t *payload = (const uint8_t *)&word;
            if (child_lay(
                    b, impl_off, impl_id, &ibag, frames[i].id, nm, 0u, payload, 8u, 0, 0u,
                    &fid, &foff
                )
                != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
            }
            frames[i].off = foff;
            /* the param objects answer the argv binding: the
             * caller's args land in them (the slot door writes the
             * result object the call names — the params ride the
             * argv, the callee's frames bind by position) */
        }
        /* the frame words of the Impl: hold.inst.head/count name
         * the frame ring for a later round; the children ARE the
         * Impl's bag */
    }
    return 0u;
}

/* ------------------------------------------------------------------ */
/* the module lowering: the public door's walk                         */
/* ------------------------------------------------------------------ */

/* the callback: answer the OBJECT ID a name resolves to (a const,
 * a laid refuse word, or 0) */
static uint64_t mod_name_obj(uint16_t name_idx, void *ctx_v) {
    mod_ctx_t *m = (mod_ctx_t *)ctx_v;
    if (name_idx >= LOWER_MAX_SYMBOLS) {
        return 0u;
    }
    if (m->has_const[name_idx]) {
        return m->const_ids[name_idx];
    }
    if (m->has_word[name_idx]) {
        return m->refuse_words[name_idx];
    }
    return 0u;
}

int pymergetic_rxf_intrinsic_flow_lower(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t module_id,
    const uint8_t *text, size_t text_len, pymergetic_rxf_intrinsic_flow_lowered_t *out
) {
    if (band == 0 || io_frontier == 0 || text == 0 || out == 0) {
        return -1;
    }
    if (text_len == 0u || text_len > (LOWER_MAX_TEXT * 4u)) {
        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
        out->nobjects = 0u;
        return 0;
    }

    /* the module object: its bag words must exist */
    size_t module_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, module_id, &module_off) != 0) {
        return -1;
    }
    {
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (pymergetic_rxf_intrinsic_core_layout_read(band + module_off, &lay) != 0) {
            return -1;
        }
        uint8_t c3 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 3u);
        if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD) == 0u
            || (c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT) == 0u) {
            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_MODULE;
            out->nobjects = 0u;
            return 0;
        }
    }

    /* the parse */
    static parse_t p;
    static line_t lines[LOWER_MAX_LINES];
    memset(&p, 0, sizeof(p));
    size_t nlines = 0u;
    if (lines_split(text, text_len, lines, LOWER_MAX_LINES, &nlines) != 0) {
        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
        out->nobjects = 0u;
        return 0;
    }
    uint64_t refuse = parse_module(&p, text, text_len, lines, nlines);
    if (refuse != 0u) {
        out->refuse = refuse;
        out->nobjects = 0u;
        return 0;
    }

    /* the build */
    static build_t b;
    memset(&b, 0, sizeof(b));
    b.band = band;
    b.band_len = band_len;
    b.io_frontier = io_frontier;
    b.p = &p;
    b.module_id = module_id;
    b.module_off = module_off;
    b.refuse = 0u;
    b.nobjects = 0u;
    if (bag_read(&b, module_off, &b.mod_bag) != 0) {
        return -1;
    }

    static mod_ctx_t mc;
    memset(&mc, 0, sizeof(mc));
    mc.b = &b;
    mc.p = &p;
    mc.struct_face = 0u;
    mc.struct_impl = 0u;

    /* the answers */
    out->refuse = 0u;
    out->nobjects = 0u;
    out->doc_id = 0u;
    out->struct_face_id = 0u;
    out->struct_impl_id = 0u;
    out->first_fn_face_id = 0u;
    out->first_fn_impl_id = 0u;

    /* PASS 1 — the doc, notes, imports, consts: module children */
    for (uint16_t i = 0u; i < p.nnodes; ++i) {
        node_t *n = &p.nodes[i];
        switch (n->kind) {
        case NODE_DOC: {
            if (n->parent != LOWER_NONE) {
                continue; /* a construct's doc: laid with it */
            }
            uint64_t id = 0u;
            size_t off = 0u;
            if (child_lay(
                    &b, module_off, module_id, &b.mod_bag, 0u, "doc", 0u,
                    (const uint8_t *)&p.texts[n->text_at], n->text_len, 0, 0u, &id, &off
                )
                != 0) {
                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                out->nobjects = 0u;
                return 0;
            }
            out->doc_id = id;
            break;
        }
        case NODE_NOTE: {
            uint64_t id = 0u;
            size_t off = 0u;
            if (child_lay(
                    &b, module_off, module_id, &b.mod_bag, 0u, 0, 0u,
                    (const uint8_t *)&p.texts[n->text_at], n->text_len, 0, 0u, &id, &off
                )
                != 0) {
                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                out->nobjects = 0u;
                return 0;
            }
            break;
        }
        case NODE_IMPORT: {
            /* from PATH import NAME — resolve PATH.NAME against the
             * band's tree (find), the Face id rides type.face */
            char path_name[LOWER_MAX_PATH + LOWER_MAX_NAME + 2u];
            size_t at = 0u;
            for (uint16_t c = 0u; c < n->text_len; ++c) {
                path_name[at++] = p.texts[n->text_at + c];
            }
            path_name[at++] = '.';
            {
                const char *nm = p.names[n->name];
                size_t nl = c_strlen(nm);
                for (size_t c = 0u; c < nl; ++c) {
                    path_name[at++] = nm[c];
                }
            }
            path_name[at] = '\0';
            size_t face_off = 0u;
            if (pymergetic_rxf_intrinsic_core_find(
                    band, band_len, (const uint8_t *)path_name, at, &face_off
                )
                != 0) {
                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                out->nobjects = 0u;
                return 0;
            }
            uint64_t face_id = 0u;
            {
                pymergetic_rxf_intrinsic_core_layout_t lay;
                if (pymergetic_rxf_intrinsic_core_layout_read(band + face_off, &lay) != 0) {
                    return -1;
                }
                size_t place = 0u;
                if (pymergetic_rxf_intrinsic_core_word_place(
                        &lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
                    )
                    != 0) {
                    return -1;
                }
                face_id = pymergetic_rxf_intrinsic_core_word_read(band + face_off + place, 8u);
            }
            uint64_t id = 0u;
            size_t off = 0u;
            if (child_lay(
                    &b, module_off, module_id, &b.mod_bag, 0u, p.names[n->name], face_id, 0,
                    0u, 0, 0u, &id, &off
                )
                != 0) {
                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                out->nobjects = 0u;
                return 0;
            }
            break;
        }
        case NODE_CONST: {
            /* TYPE NAME = NUMBER — the scalar resolves through the
             * earlier imports (u16/u32); the object carries the
             * type.face and the number as the payload word */
            uint8_t width = 0u;
            if (scalar_width_of(p.names[n->type], &width) != 0) {
                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                out->nobjects = 0u;
                return 0;
            }
            /* the scalar's Face id: the import object of the same
             * name resolved in PASS 1's earlier nodes — walk the
             * laid imports back */
            uint64_t face_id = 0u;
            for (uint16_t k = 0u; k < i; ++k) {
                if (p.nodes[k].kind == NODE_IMPORT && p.nodes[k].name == n->type) {
                    /* the import object at module_off's bag: its
                     * type.face is what the const carries */
                    face_id = 1u; /* found: resolved below via the tree */
                    break;
                }
            }
            /* resolve the scalar Face through the module's OWN
             * children (the laid import names it) — the honest
             * walk: find the import child's type.face */
            if (face_id == 0u) {
                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                out->nobjects = 0u;
                return 0;
            }
            /* the import child's type.face: walk the module's bag */
            {
                uint64_t cur = b.mod_bag.head;
                for (uint64_t c = 0u; c < b.mod_bag.count && cur != 0u; ++c) {
                    size_t coff = 0u;
                    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, cur, &coff) != 0) {
                        return -1;
                    }
                    pymergetic_rxf_intrinsic_core_layout_t lay;
                    if (pymergetic_rxf_intrinsic_core_layout_read(band + coff, &lay) != 0) {
                        return -1;
                    }
                    /* the name matches the type spelling */
                    if (lay.name_bytes == c_strlen(p.names[n->type])) {
                        uint8_t nbuf[256];
                        int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                            band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf,
                            sizeof(nbuf)
                        );
                        if (got > 0
                            && c_streq(p.names[n->type], nbuf, (size_t)got) == 1) {
                            /* the import child names the scalar: its
                             * type.face PREFIX field is the Face id (the
                             * layout's type_face is only the is-set flag) */
                            if (type_face_of(band, coff, &face_id) == 0) {
                                break;
                            }
                        }
                    }
                    /* item.next */
                    if (pymergetic_rxf_intrinsic_core_word_get(
                            band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                        )
                        != 0) {
                        return -1;
                    }
                }
                if (face_id == 0u) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                    out->nobjects = 0u;
                    return 0;
                }
            }
            uint64_t id = 0u;
            size_t off = 0u;
            uint64_t word = n->value;
            if (child_lay(
                    &b, module_off, module_id, &b.mod_bag, 0u, p.names[n->name], face_id,
                    (const uint8_t *)&word, 8u, 0, 0u, &id, &off
                )
                != 0) {
                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                out->nobjects = 0u;
                return 0;
            }
            if (n->name < LOWER_MAX_SYMBOLS) {
                mc.const_ids[n->name] = id;
                mc.has_const[n->name] = 1;
            }
            /* the const's doc child (a docstring right after the
             * const line): a doc object under the module, right
             * after the const — bag order is the print order */
            {
                uint16_t doc_node = LOWER_NONE;
                for (uint16_t j = (uint16_t)(i + 1u); j < p.nnodes; ++j) {
                    if (p.nodes[j].kind == NODE_DOC && p.nodes[j].parent == i) {
                        doc_node = j;
                        break;
                    }
                }
                if (doc_node != LOWER_NONE) {
                    uint64_t did = 0u;
                    size_t doff = 0u;
                    if (child_lay(
                            &b, module_off, module_id, &b.mod_bag, 0u, "doc", 0u,
                            (const uint8_t *)&p.texts[p.nodes[doc_node].text_at],
                            p.nodes[doc_node].text_len, 0, 0u, &did, &doff
                        )
                        != 0) {
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                        out->nobjects = 0u;
                        return 0;
                    }
                }
            }
            break;
        }
        case NODE_STRUCT: {
            /* the struct: Face (lowercase name) + Impl (the layout)
             * + the field objects + the field pairs */
            uint64_t refuse_s = 0u;
            /* the fieldrefs: the width and offset per field (the
             * ctx's stable storage — the def bodies read them) */
            fieldref_t *frefs = mc.fields;
            unsigned nf = 0u;
            uint64_t offset = 0u;
            for (uint16_t f = n->body_start; f != LOWER_NONE && f < n->body_end && f < p.nnodes;
                 ++f) {
                if (p.nodes[f].parent != i || p.nodes[f].kind != NODE_FIELD) {
                    continue;
                }
                uint8_t width = 0u;
                if (scalar_width_of(p.names[p.nodes[f].type], &width) != 0) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                    out->nobjects = 0u;
                    return 0;
                }
                if (nf >= LOWER_MAX_FIELDS) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    out->nobjects = 0u;
                    return 0;
                }
                frefs[nf].name = p.nodes[f].name;
                frefs[nf].width = width;
                frefs[nf].offset = offset;
                frefs[nf].field_obj = 0u;
                frefs[nf].type_face = 0u;
                offset += (uint64_t)width;
                ++nf;
            }
            mc.nfields = nf;

            /* mint the family: Face, Impl, the fields */
            uint64_t face_id = 0u;
            uint64_t impl_id = 0u;
            if (id_mint(&b, &face_id) != 0 || id_mint(&b, &impl_id) != 0) {
                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                out->nobjects = 0u;
                return 0;
            }
            uint64_t field_ids[LOWER_MAX_FIELDS];
            for (unsigned f = 0u; f < nf; ++f) {
                if (id_mint(&b, &field_ids[f]) != 0) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                    out->nobjects = 0u;
                    return 0;
                }
                frefs[f].field_obj = field_ids[f];
            }

            /* the struct Face: the lowercase name (the naming law) */
            char lname[LOWER_MAX_NAME];
            {
                const char *nm = p.names[n->name];
                size_t nl = c_strlen(nm);
                if (nl >= sizeof(lname)) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    out->nobjects = 0u;
                    return 0;
                }
                for (size_t c = 0u; c < nl; ++c) {
                    lname[c] = (char)lower_byte((uint8_t)nm[c]);
                }
                lname[nl] = '\0';
            }
            {
                /* the Face lays as a module CHILD: the item words ride
                 * the spec, the splice rewrites the ring */
                pymergetic_rxf_intrinsic_core_make_word_t extra[3];
                extra[0].caps_k = 4u;
                extra[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD;
                extra[0].value = impl_id;
                extra[1].caps_k = 4u;
                extra[1].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT;
                extra[1].value = 1u;
                extra[2].caps_k = 4u;
                extra[2].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT;
                extra[2].value = impl_id;
                uint64_t fid = 0u;
                size_t foff = 0u;
                if (child_lay(
                        &b, module_off, module_id, &b.mod_bag, face_id, lname, 0u, 0, 0u,
                        extra, 3u, &fid, &foff
                    )
                    != 0) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                    out->nobjects = 0u;
                    return 0;
                }
            }

            /* the struct Impl: layout.width, layout.field.count +
             * the pairs; the doc child when the struct has one */
            {
                /* the doc child of the struct */
                uint16_t doc_node = LOWER_NONE;
                for (uint16_t j = (uint16_t)(i + 1u); j < p.nnodes; ++j) {
                    if (p.nodes[j].kind == NODE_DOC && p.nodes[j].parent == i) {
                        doc_node = j;
                        break;
                    }
                }
                pymergetic_rxf_intrinsic_core_make_t spec;
                len_empty(&spec.len);
                /* the field pairs after the last word */
                uint8_t pairs[LOWER_MAX_FIELDS * 16u];
                size_t pairs_bytes = 0u;
                for (unsigned f = 0u; f < nf; ++f) {
                    pymergetic_rxf_intrinsic_core_word_write(pairs + pairs_bytes, 8u, field_ids[f]);
                    pairs_bytes += 8u;
                    pymergetic_rxf_intrinsic_core_word_write(
                        pairs + pairs_bytes, 8u, frefs[f].offset
                    );
                    pairs_bytes += 8u;
                }
                spec.pairs = pairs;
                spec.pairs_bytes = pairs_bytes;
                unsigned w = 0u;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
                spec.words[w].value = impl_id;
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
                spec.words[w].value = face_id; /* the tree law: an Impl hangs under its Face */
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
                spec.words[w].value = 0u; /* the fields + doc splice in below */
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 4u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV;
                spec.words[w].value = impl_id;
                ++w;
                spec.words[w].caps_k = 4u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT;
                spec.words[w].value = impl_id;
                ++w;
                spec.words[w].caps_k = 4u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND;
                spec.words[w].value = face_id;
                ++w;
                spec.words[w].caps_k = 5u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH;
                spec.words[w].value = offset; /* the instance width */
                ++w;
                spec.words[w].caps_k = 5u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT;
                spec.words[w].value = nf;
                ++w;
                spec.nwords = w;
                size_t off = 0u;
                if (obj_lay(&b, &spec, &off) != 0) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                    out->nobjects = 0u;
                    return 0;
                }
                mc.struct_face = face_id;
                mc.struct_impl = impl_id;
                out->struct_face_id = face_id;
                out->struct_impl_id = impl_id;
                (void)doc_node;
                (void)refuse_s;
                /* the field objects under the Impl */
                bag_t ibag;
                ibag.head = 0u;
                ibag.count = 0u;
                for (unsigned f = 0u; f < nf; ++f) {
                    /* find the field node again (the words) */
                    uint16_t fnode = LOWER_NONE;
                    unsigned seen = 0u;
                    for (uint16_t j = n->body_start;
                         j != LOWER_NONE && j < n->body_end && j < p.nnodes; ++j) {
                        if (p.nodes[j].parent != i || p.nodes[j].kind != NODE_FIELD) {
                            continue;
                        }
                        if (seen == f) {
                            fnode = j;
                            break;
                        }
                        ++seen;
                    }
                    if (fnode == LOWER_NONE) {
                        return -1;
                    }
                    /* the scalar Face: the module's import of the
                     * type spelling */
                    uint64_t scalar_face = 0u;
                    {
                        uint64_t cur = b.mod_bag.head;
                        for (uint64_t c = 0u; c < b.mod_bag.count && cur != 0u; ++c) {
                            size_t coff = 0u;
                            if (pymergetic_rxf_intrinsic_index_lookup(
                                    band, band_len, cur, &coff
                                )
                                != 0) {
                                return -1;
                            }
                            pymergetic_rxf_intrinsic_core_layout_t lay;
                            if (pymergetic_rxf_intrinsic_core_layout_read(band + coff, &lay)
                                != 0) {
                                return -1;
                            }
                            if (lay.name_bytes == c_strlen(p.names[p.nodes[fnode].type])) {
                                uint8_t nbuf[256];
                                int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                                    band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf,
                                    sizeof(nbuf)
                                );
                                if (got > 0
                                    && c_streq(p.names[p.nodes[fnode].type], nbuf, (size_t)got)
                                       == 1) {
                                    /* the import names the scalar: its
                                     * type.face PREFIX field is the Face id */
                                    if (type_face_of(band, coff, &scalar_face) == 0) {
                                        break;
                                    }
                                }
                            }
                            if (pymergetic_rxf_intrinsic_core_word_get(
                                    band + coff, 3u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                                )
                                != 0) {
                                return -1;
                            }
                        }
                    }
                    if (scalar_face == 0u) {
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                        out->nobjects = 0u;
                        return 0;
                    }
                    /* the field object: me/prev/next/parent(impl) +
                     * layout.offset/ref.face/ref.impl/marker */
                    pymergetic_rxf_intrinsic_core_make_word_t extra[4];
                    unsigned ne = 0u;
                    extra[ne].caps_k = 5u;
                    extra[ne].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_OFFSET;
                    extra[ne].value = frefs[f].offset;
                    ++ne;
                    extra[ne].caps_k = 5u;
                    extra[ne].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE;
                    extra[ne].value = scalar_face;
                    ++ne;
                    extra[ne].caps_k = 5u;
                    extra[ne].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL;
                    extra[ne].value = 0u; /* the scalar Impl: pinned at lower time below */
                    ++ne;
                    extra[ne].caps_k = 5u;
                    extra[ne].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_MARKER;
                    extra[ne].value = 0u;
                    ++ne;
                    uint64_t fid2 = 0u;
                    size_t foff2 = 0u;
                    if (child_lay(
                            &b, off, impl_id, &ibag, field_ids[f],
                            p.names[p.nodes[fnode].name], 0u, 0, 0u, extra, ne, &fid2, &foff2
                        )
                        != 0) {
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                        out->nobjects = 0u;
                        return 0;
                    }
                    /* the ref.impl: the scalar Face's current Impl */
                    {
                        size_t sface_off = 0u;
                        if (pymergetic_rxf_intrinsic_index_lookup(
                                band, band_len, scalar_face, &sface_off
                            )
                            != 0) {
                            return -1;
                        }
                        pymergetic_rxf_intrinsic_core_layout_t sface;
                        if (pymergetic_rxf_intrinsic_core_layout_read(band + sface_off, &sface)
                            != 0) {
                            return -1;
                        }
                        size_t place = 0u;
                        if (pymergetic_rxf_intrinsic_core_word_place(
                                &sface, 4u,
                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place
                            )
                            != 0) {
                            return -1;
                        }
                        uint64_t simpl = pymergetic_rxf_intrinsic_core_word_read(
                            band + sface_off + place, 8u
                        );
                        if (pymergetic_rxf_intrinsic_core_word_set(
                                band + foff2, 5u,
                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL, simpl
                            )
                            != 0) {
                            return -1;
                        }
                    }
                }
                /* the struct doc child under the Impl */
                if (doc_node != LOWER_NONE) {
                    uint64_t did = 0u;
                    size_t doff = 0u;
                    if (child_lay(
                            &b, off, impl_id, &ibag, 0u, "doc", 0u,
                            (const uint8_t *)&p.texts[p.nodes[doc_node].text_at],
                            p.nodes[doc_node].text_len, 0, 0u, &did, &doff
                        )
                        != 0) {
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                        out->nobjects = 0u;
                        return 0;
                    }
                }
            }
            break;
        }
        case NODE_DEF: {
            /* the def: the stream build + the objects */
            uint64_t r = def_lower(&b, &p, i, module_id, mc.fields, mc.nfields, mod_name_obj, &mc, out);
            if (r != 0u) {
                out->refuse = r;
                out->nobjects = 0u;
                return 0;
            }
            /* the def's doc child: laid under THIS def's Impl (the
             * doc node's parent names the def; the Impl id rode
             * def_lower's answer) */
            {
                uint16_t doc_node = LOWER_NONE;
                for (uint16_t j = (uint16_t)(i + 1u); j < p.nnodes; ++j) {
                    if (p.nodes[j].kind == NODE_DOC && p.nodes[j].parent == i) {
                        doc_node = j;
                        break;
                    }
                }
                if (doc_node != LOWER_NONE && out->first_fn_impl_id != 0u) {
                    /* THIS def's Impl: the current word the Face
                     * names — the loop's node i is the def; its
                     * Face's current Impl answers the id */
                    uint64_t this_impl = 0u;
                    {
                        /* walk the module's bag for the def's Face
                         * (the name matches p.names[p.nodes[i].name])
                         * — the Face's current names the Impl */
                        uint64_t cur = b.mod_bag.head;
                        for (uint64_t c = 0u; c < b.mod_bag.count && cur != 0u; ++c) {
                            size_t coff = 0u;
                            if (pymergetic_rxf_intrinsic_index_lookup(
                                    band, band_len, cur, &coff
                                )
                                != 0) {
                                return -1;
                            }
                            pymergetic_rxf_intrinsic_core_layout_t clay;
                            if (pymergetic_rxf_intrinsic_core_layout_read(band + coff, &clay)
                                != 0) {
                                return -1;
                            }
                            if (clay.name_bytes
                                == c_strlen(p.names[p.nodes[i].name])) {
                                uint8_t nbuf[256];
                                int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                                    band + coff, pymergetic_rxf_intrinsic_core_bytes_name,
                                    nbuf, sizeof(nbuf)
                                );
                                if (got > 0
                                    && c_streq(p.names[p.nodes[i].name], nbuf, (size_t)got)
                                       == 1) {
                                    if (pymergetic_rxf_intrinsic_core_word_get(
                                            band + coff, 4u,
                                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                            &this_impl
                                        )
                                        != 0) {
                                        return -1;
                                    }
                                    break;
                                }
                            }
                            if (pymergetic_rxf_intrinsic_core_word_get(
                                    band + coff, 3u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                                )
                                != 0) {
                                return -1;
                            }
                        }
                    }
                    if (this_impl != 0u) {
                        size_t fimpl_off = 0u;
                        if (pymergetic_rxf_intrinsic_index_lookup(
                                band, band_len, this_impl, &fimpl_off
                            )
                            == 0) {
                            bag_t ibag;
                            if (bag_read(&b, fimpl_off, &ibag) != 0) {
                                return -1;
                            }
                            uint64_t did = 0u;
                            size_t doff = 0u;
                            if (child_lay(
                                    &b, fimpl_off, this_impl, &ibag, 0u, "doc", 0u,
                                    (const uint8_t *)&p.texts[p.nodes[doc_node].text_at],
                                    p.nodes[doc_node].text_len, 0, 0u, &did, &doff
                                )
                                != 0) {
                                out->refuse =
                                    PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                                out->nobjects = 0u;
                                return 0;
                            }
                        }
                    }
                }
            }
            break;
        }
        default:
            break;
        }
    }

    out->nobjects = b.nobjects;
    out->frontier = *io_frontier;
    out->refuse = 0u;
    return 0;
}
