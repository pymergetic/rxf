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

/* a prefix check (spells tests equality) */
static int starts_with(const uint8_t *text, size_t len, const char *prefix) {
    size_t i = 0u;
    while (i < len && prefix[i] != '\0' && text[i] == (uint8_t)prefix[i]) {
        ++i;
    }
    return prefix[i] == '\0';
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

/* lowercase a CamelCase name into out (band path spelling) */
static void camel_lower(const char *src, char *out, size_t cap) {
    size_t i = 0u;
    while (src[i] != '\0' && i + 1u < cap) {
        out[i] = (char)lower_byte((uint8_t)src[i]);
        ++i;
    }
    out[i] = '\0';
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
#define NODE_ENUM 12u
#define NODE_MEMBER 13u  /* an enum member: name + the value word */
#define NODE_WHILE 14u
#define NODE_ELIF 15u
#define NODE_ELSE 16u
#define NODE_FNBIND 17u  /* Fn<SIG> NAME = DEF_NAME — a bare fn binding */
#define NODE_CALL 18u    /* a call statement or a return's call argument */
#define NODE_CLASS 19u   /* class Name: — a type Face + Impl + fields/methods */
#define NODE_EXPRSTMT 20u /* a bare call statement (self.swap(p)) */
#define NODE_BLOCKNOTE 21u /* round 17 — the ### block note: one object, the trimmed payload */
/* the IF node's chain: an IF/ELIF whose else arm holds another
 * branch names it through base (the chained node's index); an
 * ELSE node names its head through parent (the statement walk
 * reads the chain through it) */

#define LOWER_MAX_LINE 400u
/* ROUND 18 — THE SELFHOST ROOM: the .rx translator sources
 * (src/pymergetic/rxf/selfhost/{lower,print}.rx) are the first
 * MODULES the door lowers that exceed the round-16/17 tour's
 * budget — the composed translator's own text walks ~300 lines
 * and ~250 nodes. The caps are the door's own room (the
 * streaming law: fixed stacks, refuse on overflow); round 18
 * grows the module-level budget so the door can lower its own
 * successor. The per-def caps (stream, locals, params) stay
 * tour-sized — the translator's defs fit them. */
/* ROUND 19 — THE DEF-BODY GRAMMAR GROWS: the composed lower's
 * def-body pass walks ~1750 lines (round 18's was 827); the
 * door's own room doubles again so it can lower its own
 * successor (the same law round 18 applied: lines 200->1024).
 * ROUND 20 — THE WRITER'S ROOM: the round-20 grammar (the
 * tail-fold law, the slot bridge, the free-tail law) pushed
 * the composed lower past 2048 lines; the cap doubles again
 * (the same law: the door lowers its own successor). */
#define LOWER_MAX_LINES 4096u
#define LOWER_MAX_NAME 64u
#define LOWER_MAX_PATH 192u
/* ROUND 19 — the composed def-body pass grows the node budget
 * (the round-18 door's own text walked ~250; the statement
 * grammar's dispatch tree walks ~1100).
 * ROUND 20 — THE WRITER'S ROOM: the round-20 grammar (the digit
 * law, the tail-fold laws, the loop walkers) pushed the door's
 * own text past 2048 nodes; the cap doubles again (the same
 * law: the door lowers its own successor). */
#define LOWER_MAX_NODES 4096u
/* ROUND 19 — the composed state struct grew to 24 fields (the
 * def-body pass's registers); the tour's structs were 3-5. */
#define LOWER_MAX_FIELDS 32u
#define LOWER_MAX_PARAMS 6u
/* ROUND 18 — THE SELFHOST ROOM: a composed translator's def folds
 * mint a temp per operand — the door's own defs (the .rx sources
 * under src/pymergetic/rxf/selfhost/) walk ~130 fold temps per
 * def; 32 was the round-16 tour's shape. 160 with the frame_t
 * array still small on the def build's stack.
 *
 * ROUND 19 — THE DEF-BODY GRAMMAR GROWS: the composed lower's
 * def-body pass (round 19 — language.md's selfhost section)
 * walks ~450 nodes and ~2600 etoks over ~520 lines; the per-def
 * fold of the biggest composed def mints ~300 frame temps.
 * 512/4096/320 keep the streaming law (fixed stacks, refuse on
 * overflow) while the door lowers its own successor. */
#define LOWER_MAX_LOCALS 320u
/* ROUND 19 — the composed def-body grammar's own text names
 * ~450 distinct spellings (the dispatch defs, the scratch
 * helpers, the register words); 192 was the tour's shape. */
#define LOWER_MAX_SYMBOLS 1024u
#define LOWER_MAX_STREAM 4096u
/* ROUND CX — THE COMPOSED CONSTRUCTS' SPELLERS: the
 * print door's class walk (the field/default/marker
 * spellers, the consume walks) crosses the round-22
 * per-def stream room 1024; the cap doubles twice (the
 * same law rounds 19-20 applied: the door lowers its own
 * successor). */
/* ROUND 19 — the composed def-body grammar's docstrings
 * total ~18 KiB (109 defs, one doc each); the tour's texts
 * arena was 16 KiB. ROUND 22 — the selfhost's own docstrings
 * grew with the tail-fold/then-index/post-close laws (the
 * round's source carries ~2.5 KiB more doc text) and the
 * arena crossed its brim: doubled. */
#define LOWER_MAX_TEXT 65536u
#define LOWER_MAX_WORDS 16u        /* one make's word room (the family sets) */
#define LOWER_MAX_ETOKS 16384u      /* the expression tokens of one module (rounds 19/22 doubled it; ROUND CX doubles again — the composed constructs' emit-heavy spellers cross the room the round-22 door left) */
#define LOWER_MAX_NESTING 8u       /* the open-construct stack (class/def nesting) */
#define LOWER_PARAM_MARK 0xFFu      /* the DECL scalar mark of a parameter */
#define PRE_MINT_MARK 0x1000000000000000ull /* the value2 bit: a pre-minted id rides below */

typedef struct {
    uint8_t kind;
    uint8_t scalar;      /* DECL: the width bytes / LOWER_PARAM_MARK; CONST: unused */
    uint8_t cond_op;     /* IF/ELIF/WHILE: the slot word */
    uint8_t nparams;     /* DEF: how many param DECL children follow; CALL: how many arg words ride value2 */
    uint64_t value;      /* CONST/MEMBER: the number; DEF: the recursion clause word */
    uint64_t value2;     /* CALL: the argument expression words (base|attr<<16|rhs<<32|rhs_attr<<48, name<<16: a bare name) */
    uint16_t line;
    uint16_t parent;
    uint16_t name;
    uint16_t type;       /* the type spelling index */
    uint16_t base;       /* IF/RETURN: the base name; ASSIGN: the target base */
    uint16_t attr;       /* IF/RETURN/ASSIGN: the attribute spelling */
    uint16_t attr2;      /* ASSIGN/IF/RETURN: the second attribute (self.a.b paths) */
    uint16_t rhs;        /* ASSIGN/IF: the right-hand base */
    uint16_t rhs_attr;   /* ASSIGN/IF: the right-hand attribute */
    uint16_t body_start; /* STRUCT: its fields; DEF: its statements; IF/ELIF/WHILE: its block */
    uint16_t body_end;
    uint16_t expr_at;    /* the statement's expression tokens (etoks[]): IF/ELIF/WHILE
                          * the condition, RETURN the answer, ASSIGN the RHS, CALL the args */
    uint16_t expr_len;
    uint16_t text_at;    /* DOC/NOTE/IMPORT: the payload start in texts[] */
    uint16_t text_len;
    uint16_t doc;        /* the construct's doc node (LOWER_NONE: none) */
} node_t;

/* one expression token: a path (NAME[.attr[.attr2]]), a number
 * literal, an operator, a call's argument list. The tour's
 * expression grammar: PATH OP PATH, a bare PATH, a NUMBER, a
 * CALL NAME(arg PATHS) — enough for echo.rx, no more. */
typedef struct {
    uint8_t kind;    /* ETOK_PATH / ETOK_NUM / ETOK_OP / ETOK_ARG / ETOK_END */
    uint16_t name;   /* PATH: the base; OP: the operator spelling */
    uint16_t attr;   /* PATH: the first attribute */
    uint16_t attr2;  /* PATH: the second attribute */
    uint64_t number; /* NUM: the literal word */
} etok_t;

#define ETOK_PATH 0u
#define ETOK_NUM 1u
#define ETOK_OP 2u
#define ETOK_CALL 3u /* the callee name + the argument count (postfix: after the args) */
#define ETOK_NONE 4u /* the none literal (round 17 — the empty Option the genesis ships) */
#define ETOK_MCALL 5u /* round 17 — the method call: name = the method, attr = the base */

typedef struct {
    node_t nodes[LOWER_MAX_NODES];
    uint16_t nnodes;
    char names[LOWER_MAX_SYMBOLS][LOWER_MAX_NAME];
    uint16_t nnames;
    char texts[LOWER_MAX_TEXT];
    size_t texts_used;
    etok_t etoks[LOWER_MAX_ETOKS];
    uint16_t netoks;
} parse_t;

/* ROUND 20 — THE 64KB LINE LAW: the line cursor's at/len grew to
 * size_t — the composed translator's own text crossed 64KB
 * (66034 bytes) and every offset past 65535 wrapped in the
 * uint16 fields; the docstring joiner read wrong bytes, the
 * closers never matched, and the lowering refused SYNTAX. The
 * door's own text is the first that crossed the bound (the
 * tour stayed under it); the wrap was silent until round 20's
 * grammar grew the file. indent stays uint16 (a line's
 * leading spaces are far under the wrap). */
typedef struct {
    uint16_t indent;
    size_t at;
    size_t len;
} line_t;

/* the line splitter: the text to lines (the '\r' stripped) */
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
        out[n].at = start;
        out[n].len = len;
        out[n].indent = 0u;
        ++n;
    }
    *out_n = n;
    return 0;
}

/* the word cursor of one line (the keyword/ident split — the
 * expression tokenizer owns its own character cursor; this one
 * serves the construct heads) */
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
    n->value2 = 0u;
    n->line = line;
    n->parent = parent;
    n->name = LOWER_NONE;
    n->type = LOWER_NONE;
    n->base = LOWER_NONE;
    n->attr = LOWER_NONE;
    n->attr2 = LOWER_NONE;
    n->rhs = LOWER_NONE;
    n->rhs_attr = LOWER_NONE;
    n->body_start = LOWER_NONE;
    n->body_end = LOWER_NONE;
    n->expr_at = LOWER_NONE;
    n->expr_len = 0u;
    n->text_at = LOWER_NONE;
    n->text_len = 0u;
    n->doc = LOWER_NONE;
    return p->nnodes++;
}

/* the expression tokens: one per statement expression. The
 * tokens mint in source order; a node's expr_at/expr_len range
 * names its own. */
static int etok_add(
    parse_t *p, uint8_t kind, uint16_t name, uint16_t attr, uint16_t attr2, uint64_t number,
    uint16_t *out_at
) {
    if (p->netoks >= LOWER_MAX_ETOKS) {
        return -1;
    }
    p->etoks[p->netoks].kind = kind;
    p->etoks[p->netoks].name = name;
    p->etoks[p->netoks].attr = attr;
    p->etoks[p->netoks].attr2 = attr2;
    p->etoks[p->netoks].number = number;
    if (out_at != 0) {
        *out_at = p->netoks;
    }
    ++p->netoks;
    return 0;
}

/* ------------------------------------------------------------------ */
/* the line splitter and the word cursor                              */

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
        /* the param's TYPE: a template spelling Option<Packet>
         * hugs its <> (round 17) — the <> never split a param's
         * type word */
        while (i < len && at[i] != (uint8_t)' ' && at[i] != (uint8_t)',') {
            if (at[i] == (uint8_t)'<') {
                while (i < len && at[i] != (uint8_t)'>') {
                    ++i;
                }
                if (i >= len) {
                    return -1; /* the <> never close */
                }
            }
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

/* a decimal or 0x-hex number (the tour's literals) */
static int number_of(const uint8_t *at, size_t len, uint64_t *out) {
    if (len == 0u || len > 20u) {
        return -1;
    }
    if (len >= 2u && at[0] == (uint8_t)'0' && (at[1] == (uint8_t)'x' || at[1] == (uint8_t)'X')) {
        if (len == 2u || len > 18u) {
            return -1;
        }
        uint64_t v = 0u;
        for (size_t i = 2u; i < len; ++i) {
            uint8_t c = at[i];
            uint64_t d = 0u;
            if (c >= (uint8_t)'0' && c <= (uint8_t)'9') {
                d = (uint64_t)(c - (uint8_t)'0');
            } else if (c >= (uint8_t)'a' && c <= (uint8_t)'f') {
                d = (uint64_t)(c - (uint8_t)'a') + 10u;
            } else if (c >= (uint8_t)'A' && c <= (uint8_t)'F') {
                d = (uint64_t)(c - (uint8_t)'A') + 10u;
            } else {
                return -1;
            }
            v = (v * 16u) + d;
        }
        *out = v;
        return 0;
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

/* the scalar width of the tour's fixed-width types */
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

/* def [TYPE] NAME(PARAMS) [recursion WORD] : — the cursor sits at
 * the first word after `def`. The colon may hug the last word. */
static int def_head_parse(
    parse_t *p, const uint8_t *raw, size_t raw_len, uint16_t *out_ret, uint16_t *out_name,
    param_t *out_params, unsigned *out_nparams, uint64_t *out_recursion
) {
    *out_ret = LOWER_NONE;
    *out_recursion = LOWER_NONE;

    /* the head: [TYPE] NAME '(' params ')' [recursion WORD] ':'
     * — raw text, the '(' may hug the name. Round 17: a TYPE word
     * may carry a template spelling (Option<Packet>, List<u8>) —
     * the first-word and param walkers hug the <> themselves; a
     * '<' OUTSIDE a type word (the Fn<> value binding's own
     * shape at module level) never reaches here. */
    size_t at = 0u;
    /* the first spelling: a template TYPE may hug its <> before
     * the space/name — `Option<Packet> handle(` (round 17) */
    /* the first word; a '<' extends it through its '>' */
    while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
        ++at;
    }
    size_t first_start = at;
    while (at < raw_len && raw[at] != (uint8_t)' ' && raw[at] != (uint8_t)'\t'
           && raw[at] != (uint8_t)'(') {
        if (raw[at] == (uint8_t)'<') {
            while (at < raw_len && raw[at] != (uint8_t)'>') {
                ++at;
            }
            if (at >= raw_len) {
                return -1; /* the <> never close */
            }
        }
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

/* THE CLASS BASES HEAD (round IN - the inheritance axis):
 * `class Name(Base1, Base2):` - the raw text AFTER the class
 * name word. The bases ride a parenthesized, comma-separated
 * list of CamelCase type names before the ':'. THE CAP (the
 * streaming law): LOWER_MAX_BASES bases at most, 4 this round -
 * a fifth refuses OVERFLOW. The base names land in the names
 * arena; the node carries them through the texts arena (the
 * packed name-index list rides text_at/text_len - a class node
 * carries no other text payload). Answers 0 on success, -1 on
 * a syntax error, -2 on the cap. */
#define LOWER_MAX_BASES 4u

static int class_bases_parse(
    parse_t *p, const uint8_t *raw, size_t raw_len, uint16_t *out_at, uint16_t *out_n
) {
    *out_at = LOWER_NONE;
    *out_n = 0u;
    size_t at = 0u;
    /* no '(' at all: no bases (the round-17 shape stays lawful —
     * the name-stop may have consumed at the ':' of a plain
     * `class Name:` head; the ':' tail IS the empty case) */
    while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
        ++at;
    }
    if (at >= raw_len || raw[at] == (uint8_t)':' || raw[at] != (uint8_t)'(') {
        return (at == raw_len || raw[at] == (uint8_t)':') ? 0 : -1;
    }
    ++at;
    /* the names: NAME[, NAME]*')' then only spaces to the line end */
    uint16_t idx[LOWER_MAX_BASES];
    unsigned n = 0u;
    for (;;) {
        while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
            ++at;
        }
        if (at >= raw_len) {
            return -1; /* the ')' never closed */
        }
        if (raw[at] == (uint8_t)')') {
            ++at;
            break;
        }
        size_t start = at;
        while (at < raw_len && raw[at] != (uint8_t)',' && raw[at] != (uint8_t)')'
               && raw[at] != (uint8_t)' ' && raw[at] != (uint8_t)'\t') {
            ++at;
        }
        if (start == at) {
            return -1; /* a stray comma or an empty base */
        }
        if (!is_alpha(raw[start])) {
            return -1; /* a base is a CamelCase type name */
        }
        if (n >= LOWER_MAX_BASES) {
            return -2; /* the cap: 4 bases this round */
        }
        uint16_t nm = name_add(p, raw + start, at - start);
        if (nm == LOWER_NONE) {
            return -1;
        }
        idx[n] = nm;
        ++n;
        while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
            ++at;
        }
        if (at < raw_len && raw[at] == (uint8_t)',') {
            ++at;
            continue;
        }
        if (at < raw_len && raw[at] == (uint8_t)')') {
            ++at;
            break;
        }
        return -1; /* anything else between bases refuses */
    }
    /* the tail: only spaces, then the head's ':' may follow the ')' */
    while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
        ++at;
    }
    if (at >= raw_len || raw[at] != (uint8_t)':') {
        return -1; /* the head must close with the colon */
    }
    ++at;
    while (at < raw_len && (raw[at] == (uint8_t)' ' || raw[at] == (uint8_t)'\t')) {
        ++at;
    }
    if (at != raw_len) {
        return -1; /* past the colon: only spaces */
    }
    /* the packed list into the texts arena: N two-byte indexes */
    if (p->texts_used + (size_t)n * 2u + 1u > LOWER_MAX_TEXT) {
        return -1;
    }
    uint16_t start = (uint16_t)p->texts_used;
    for (unsigned i = 0u; i < n; ++i) {
        p->texts[p->texts_used++] = (char)(idx[i] & 0xFFu);
        p->texts[p->texts_used++] = (char)((idx[i] >> 8) & 0xFFu);
    }
    p->texts_used += 1u; /* the NUL keeps the arena's C-string law */
    *out_at = start;
    *out_n = (uint16_t)n;
    return 0;
}

/* ------------------------------------------------------------------ */
/* the expression tokenizer: infix text to postfix tokens              */
/*                                                                     */
/* THE TOUR'S EXPRESSION GRAMMAR (echo.rx — the whole sample, no more):*/
/*   PATH    NAME or NAME.attr or NAME.attr.attr2 (self.stats.seen)    */
/*   NUM     decimal or 0x-hex (0x00, 1500, 255, 256)                  */
/*   CALL    NAME(args) — hop(seen + 1, budget): the args are full     */
/*           expressions, the parens/commas hug freely                 */
/*   ops     + - * / % with C precedence (* / % above + -), parens   */
/*           group; the compare slots (== != < > <= >=) sit only at   */
/*           a CONDITION head (if/elif/while)                          */
/* The cursor walks CHARACTERS (the word model cannot split            */
/* `hop(seen + 1, budget)` — the parens own their commas); the tokens */
/* answer in POSTFIX order (operands first, the op behind its sides):  */
/* the builder folds them with a temp stack.                           */
/* ------------------------------------------------------------------ */

/* the character cursor of one expression */
typedef struct {
    parse_t *p;
    const uint8_t *text;
    size_t len;
    size_t at;
    int err;
} ecx_t;

/* skip spaces */
static void ec_skip(ecx_t *c) {
    while (c->at < c->len && c->text[c->at] == (uint8_t)' ') {
        ++c->at;
    }
}

/* the recursive descent: a sum of products of operands */
static int ec_sum(ecx_t *c, node_t *node);

/* one operand: a path, a number, a paren group, or a call */
static int ec_operand(ecx_t *c, node_t *node) {
    ec_skip(c);
    if (c->at >= c->len) {
        c->err = 1;
        return -1;
    }
    const uint8_t ch = c->text[c->at];
    /* a paren group */
    if (ch == (uint8_t)'(') {
        ++c->at;
        if (ec_sum(c, node) != 0) {
            return -1;
        }
        ec_skip(c);
        if (c->at >= c->len || c->text[c->at] != (uint8_t)')') {
            c->err = 1;
            return -1;
        }
        ++c->at;
        return 0;
    }
    /* a number (decimal or 0x hex) */
    if (is_digit(ch)) {
        size_t start = c->at;
        while (c->at < c->len
               && (is_digit(c->text[c->at]) || c->text[c->at] == (uint8_t)'x'
                   || (c->text[c->at] >= (uint8_t)'a' && c->text[c->at] <= (uint8_t)'f')
                   || (c->text[c->at] >= (uint8_t)'A' && c->text[c->at] <= (uint8_t)'F'))) {
            ++c->at;
        }
        uint64_t number = 0u;
        if (number_of(c->text + start, c->at - start, &number) != 0) {
            c->err = 1;
            return -1;
        }
        if (node->expr_at == LOWER_NONE) {
            node->expr_at = c->p->netoks;
        }
        if (etok_add(c->p, ETOK_NUM, LOWER_NONE, LOWER_NONE, LOWER_NONE, number, 0) != 0) {
            c->err = 1;
            return -1;
        }
        ++node->expr_len;
        return 0;
    }
    /* a path or a call */
    if (!is_alpha(ch)) {
        c->err = 1;
        return -1;
    }
    size_t start = c->at;
    while (c->at < c->len
           && (is_alpha(c->text[c->at]) || is_digit(c->text[c->at]))) {
        ++c->at;
    }
    /* THE NONE LITERAL (round 17 — language.md: the genesis ships
     * none, the empty Option): `none` in an expression is the
     * none VALUE — a word 0 object distinct from a name (an
     * author naming a local `none` refuses: the reserved names
     * law). */
    if (spells(c->text + start, c->at - start, "none")) {
        if (node->expr_at == LOWER_NONE) {
            node->expr_at = c->p->netoks;
        }
        if (etok_add(c->p, ETOK_NONE, LOWER_NONE, LOWER_NONE, LOWER_NONE, 0u, 0) != 0) {
            c->err = 1;
            return -1;
        }
        ++node->expr_len;
        return 0;
    }
    /* a call: the '(' hugs the name */
    if (c->at < c->len && c->text[c->at] == (uint8_t)'(') {
        uint16_t callee = name_add(c->p, c->text + start, c->at - start);
        if (callee == LOWER_NONE) {
            c->err = 1;
            return -1;
        }
        ++c->at; /* the '(' */
        unsigned nargs = 0u;
        ec_skip(c);
        if (c->at < c->len && c->text[c->at] == (uint8_t)')') {
            ++c->at; /* the empty call */
        } else {
            for (;;) {
                if (ec_sum(c, node) != 0) {
                    return -1;
                }
                ++nargs;
                if (nargs > LOWER_MAX_PARAMS) {
                    c->err = 1;
                    return -1;
                }
                ec_skip(c);
                if (c->at >= c->len) {
                    c->err = 1;
                    return -1;
                }
                if (c->text[c->at] == (uint8_t)',') {
                    ++c->at;
                    continue;
                }
                if (c->text[c->at] == (uint8_t)')') {
                    ++c->at;
                    break;
                }
                c->err = 1;
                return -1;
            }
        }
        if (node->expr_at == LOWER_NONE) {
            node->expr_at = c->p->netoks;
        }
        if (etok_add(c->p, ETOK_CALL, callee, LOWER_NONE, LOWER_NONE, (uint64_t)nargs, 0) != 0) {
            c->err = 1;
            return -1;
        }
        ++node->expr_len;
        return 0;
    }
    /* the dotted path: up to two dots (self.stats.seen) */
    size_t end1 = c->at;
    uint16_t base = name_add(c->p, c->text + start, end1 - start);
    if (base == LOWER_NONE) {
        c->err = 1;
        return -1;
    }
    uint16_t attr = LOWER_NONE;
    uint16_t attr2 = LOWER_NONE;
    if (c->at < c->len && c->text[c->at] == (uint8_t)'.') {
        ++c->at;
        size_t a2 = c->at;
        while (c->at < c->len
               && (is_alpha(c->text[c->at]) || is_digit(c->text[c->at]))) {
            ++c->at;
        }
        if (c->at == a2) {
            c->err = 1;
            return -1;
        }
        attr = name_add(c->p, c->text + a2, c->at - a2);
        if (attr == LOWER_NONE) {
            c->err = 1;
            return -1;
        }
        if (c->at < c->len && c->text[c->at] == (uint8_t)'.') {
            ++c->at;
            size_t a3 = c->at;
            while (c->at < c->len
                   && (is_alpha(c->text[c->at]) || is_digit(c->text[c->at]))) {
                ++c->at;
            }
            if (c->at == a3) {
                c->err = 1;
                return -1;
            }
            attr2 = name_add(c->p, c->text + a3, c->at - a3);
            if (attr2 == LOWER_NONE) {
                c->err = 1;
                return -1;
            }
        }
    }
    /* round 17 — THE METHOD CALL: `self.swap(p)` — a dotted path
     * whose '(' follows (the base.attr shape) lowers as a CALL
     * whose callee rides the PATH: the fold resolves the method
     * Face through the CLASS TABLE (the method's name), the
     * argv carries the BASE as the first argument (self rides
     * the argv bind — flow.md). */
    if (attr != LOWER_NONE && attr2 == LOWER_NONE && c->at < c->len
        && c->text[c->at] == (uint8_t)'(') {
        ++c->at; /* the '(' */
        unsigned nargs = 0u;
        ec_skip(c);
        if (c->at < c->len && c->text[c->at] == (uint8_t)')') {
            ++c->at; /* the empty call */
        } else {
            for (;;) {
                if (ec_sum(c, node) != 0) {
                    return -1;
                }
                ++nargs;
                if (nargs > LOWER_MAX_PARAMS) {
                    c->err = 1;
                    return -1;
                }
                ec_skip(c);
                if (c->at >= c->len) {
                    c->err = 1;
                    return -1;
                }
                if (c->text[c->at] == (uint8_t)',') {
                    ++c->at;
                    continue;
                }
                if (c->text[c->at] == (uint8_t)')') {
                    ++c->at;
                    break;
                }
                c->err = 1;
                return -1;
            }
        }
        if (node->expr_at == LOWER_NONE) {
            node->expr_at = c->p->netoks;
        }
        /* the callee rides the etok's NAME (the method
         * spelling), the BASE rides the attr slot, the args
         * count the number word */
        if (etok_add(c->p, ETOK_MCALL, attr, base, LOWER_NONE, (uint64_t)nargs, 0) != 0) {
            c->err = 1;
            return -1;
        }
        ++node->expr_len;
        return 0;
    }
    if (node->expr_at == LOWER_NONE) {
        node->expr_at = c->p->netoks;
    }
    if (etok_add(c->p, ETOK_PATH, base, attr, attr2, 0u, 0) != 0) {
        c->err = 1;
        return -1;
    }
    ++node->expr_len;
    return 0;
}

/* a product: operand ((* | / | %) operand)* */
static int ec_product(ecx_t *c, node_t *node) {
    if (ec_operand(c, node) != 0) {
        return -1;
    }
    for (;;) {
        ec_skip(c);
        if (c->at >= c->len) {
            return 0;
        }
        const uint8_t ch = c->text[c->at];
        if (ch == (uint8_t)'*' || ch == (uint8_t)'/' || ch == (uint8_t)'%') {
            uint16_t op = name_add(c->p, c->text + c->at, 1u);
            if (op == LOWER_NONE) {
                c->err = 1;
                return -1;
            }
            ++c->at;
            if (ec_operand(c, node) != 0) {
                return -1;
            }
            if (node->expr_at == LOWER_NONE) {
                node->expr_at = c->p->netoks;
            }
            if (etok_add(c->p, ETOK_OP, op, LOWER_NONE, LOWER_NONE, 0u, 0) != 0) {
                c->err = 1;
                return -1;
            }
            ++node->expr_len;
            continue;
        }
        return 0;
    }
}

/* a sum: product ((+ | -) product)* */
static int ec_sum(ecx_t *c, node_t *node) {
    if (ec_product(c, node) != 0) {
        return -1;
    }
    for (;;) {
        ec_skip(c);
        if (c->at >= c->len) {
            return 0;
        }
        const uint8_t ch = c->text[c->at];
        if (ch == (uint8_t)'+' || ch == (uint8_t)'-') {
            uint16_t op = name_add(c->p, c->text + c->at, 1u);
            if (op == LOWER_NONE) {
                c->err = 1;
                return -1;
            }
            ++c->at;
            if (ec_product(c, node) != 0) {
                return -1;
            }
            if (node->expr_at == LOWER_NONE) {
                node->expr_at = c->p->netoks;
            }
            if (etok_add(c->p, ETOK_OP, op, LOWER_NONE, LOWER_NONE, 0u, 0) != 0) {
                c->err = 1;
                return -1;
            }
            ++node->expr_len;
            continue;
        }
        return 0;
    }
}

/* THE EXPRESSION DOOR: fold the infix text into the node's postfix
 * tokens. A CONDITION head (if/elif/while) may carry a compare op
 * after the sum — the slot rides the node's cond_op. The compound
 * fold (a += 1) feeds its pre-tokens through `pre_tokens` (the
 * target path + the op) before the parse. Answers 0 ok. */
static int expr_postfix(parse_t *p, const uint8_t *text, size_t len, node_t *node) {
    ecx_t c;
    c.p = p;
    c.text = text;
    c.len = len;
    c.at = 0u;
    c.err = 0;
    if (ec_sum(&c, node) != 0) {
        return -1;
    }
    ec_skip(&c);
    if (c.at >= c.len) {
        return 0; /* a plain expression: no compare */
    }
    /* a compare op (the condition heads) */
    uint8_t slot = 0u;
    {
        size_t op_start = c.at;
        if (c.text[c.at] == (uint8_t)'=' && c.at + 1u < c.len
            && c.text[c.at + 1u] == (uint8_t)'=') {
            slot = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_EQ;
            c.at += 2u;
        } else if (c.text[c.at] == (uint8_t)'!' && c.at + 1u < c.len
                   && c.text[c.at + 1u] == (uint8_t)'=') {
            slot = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NE;
            c.at += 2u;
        } else if (c.text[c.at] == (uint8_t)'<' && c.at + 1u < c.len
                   && c.text[c.at + 1u] == (uint8_t)'=') {
            slot = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LE;
            c.at += 2u;
        } else if (c.text[c.at] == (uint8_t)'>' && c.at + 1u < c.len
                   && c.text[c.at + 1u] == (uint8_t)'=') {
            slot = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GE;
            c.at += 2u;
        } else if (c.text[c.at] == (uint8_t)'<') {
            slot = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LT;
            c.at += 1u;
        } else if (c.text[c.at] == (uint8_t)'>') {
            slot = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GT;
            c.at += 1u;
        } else {
            (void)op_start;
            return -1; /* a trailing word the grammar does not name */
        }
    }
    node->cond_op = slot;
    if (ec_sum(&c, node) != 0) {
        return -1;
    }
    ec_skip(&c);
    if (c.at < c.len) {
        return -1; /* nothing may follow the right side */
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* the module parse: lines to nodes                                    */
/* ------------------------------------------------------------------ */

static uint64_t parse_module(
    parse_t *p, const uint8_t *text, size_t text_len, line_t *lines, size_t nlines
) {
    (void)text_len;
    uint16_t module_doc = LOWER_NONE;
    uint16_t open_node = LOWER_NONE;   /* the struct/def/class owning the body */
    uint8_t open_kind = 0u;            /* NODE_STRUCT, NODE_DEF or NODE_CLASS */
    uint16_t body_indent = 0u;          /* the indent its statements carry */
    /* round 17 — THE OPEN STACK (the nesting law): class and def
     * bodies nest (a class inside a class, a def inside a class);
     * a line at a shallower indent than the open body pops the
     * stack back to the construct that owns that indent. The
     * stack holds (node, kind, body_indent) triples; the empty
     * stack is the module level. */
    uint16_t open_stack_node[LOWER_MAX_NESTING];
    uint8_t open_stack_kind[LOWER_MAX_NESTING];
    uint16_t open_stack_indent[LOWER_MAX_NESTING];
    unsigned open_stack_n = 0u;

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

        /* round 17 — THE OPEN-STACK POP: a content line at a
         * shallower indent than the open body returns to the
         * construct that owns that indent (the `Stats stats`
         * line after a nested class: the stack pops back to the
         * OUTER class whose body_indent is 1). A line at the
         * module level pops everything. */
        {
            int is_head = 0;
            {
                /* the construct heads spell their keyword first */
                size_t hw = 0u;
                while (hw < rest_len && rest[hw] != (uint8_t)' ') {
                    ++hw;
                }
                if (spells(rest, hw, "struct") || spells(rest, hw, "class")
                    || spells(rest, hw, "enum") || spells(rest, hw, "def")) {
                    is_head = 1;
                }
                if (hw >= 3u && starts_with(rest, hw, "Fn<")) {
                    is_head = 1; /* the fn binding: a module-level line */
                }
            }
            if (is_head && indent < body_indent) {
                /* a head at a shallower indent: pop to its owner */
                while (open_stack_n != 0u && indent < open_stack_indent[open_stack_n - 1u]) {
                    --open_stack_n;
                }
                if (open_stack_n != 0u) {
                    open_node = open_stack_node[open_stack_n - 1u];
                    open_kind = open_stack_kind[open_stack_n - 1u];
                    body_indent = open_stack_indent[open_stack_n - 1u];
                } else {
                    open_node = LOWER_NONE;
                    open_kind = 0u;
                    body_indent = 0u;
                }
            } else if (!is_head && open_kind != 0u && indent < body_indent
                       && open_stack_n != 0u) {
                /* a body line above the open indent: pop */
                while (open_stack_n != 0u && indent < open_stack_indent[open_stack_n - 1u]) {
                    --open_stack_n;
                }
                if (open_stack_n != 0u) {
                    open_node = open_stack_node[open_stack_n - 1u];
                    open_kind = open_stack_kind[open_stack_n - 1u];
                    body_indent = open_stack_indent[open_stack_n - 1u];
                } else {
                    open_node = LOWER_NONE;
                    open_kind = 0u;
                    body_indent = 0u;
                }
            }
        }

        /* the presentation: docstring, notes, comments */
        {
            /* THE DOCSTRING SHAPE (round 16 — multi-line): a line
             * that opens `"""` and closes on the SAME line is a
             * one-line doc; a line that opens without closing
             * starts a MULTI-LINE doc — the following lines join
             * the payload (with '\n') until one closes with `"""`;
             * embedded blank lines join as empty text. ONE doc
             * object either way (language.md: one per node); the
             * printer writes the joined payload back between the
             * same marks. */
            int doc_opens = (rest_len >= 3u && spells(rest, 3u, "\"\"\""));
            int doc_closes = (rest_len >= 6u && spells(rest + rest_len - 3u, 3u, "\"\"\""));
            if (doc_opens && !doc_closes) {
                /* collect the multi-line payload into ONE contiguous
                 * range: walk the source lines, build the bytes in
                 * a local buffer, lay it once. Round N1: the buffer
                 * rides THIS call's stack (parse_module never
                 * recurses) — two lowerings race nothing */
                uint8_t joined[LOWER_MAX_TEXT];
                size_t jn = 0u;
                /* the opening line's head text (past the """) */
                for (size_t i = 3u; i < rest_len; ++i) {
                    if (jn >= sizeof(joined)) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    joined[jn++] = rest[i];
                }
                size_t lj = li + 1u;
                int closed = 0;
                while (lj < nlines && !closed) {
                    line_t *cl = &lines[lj];
                    const uint8_t *cline = text + cl->at;
                    size_t cat = 0u;
                    while (cat < cl->len && cline[cat] == (uint8_t)' ') {
                        ++cat;
                    }
                    size_t clen = cl->len - cat;
                    const uint8_t *crest = cline + cat;
                    size_t marks = 0u;
                    if (clen >= 3u && spells(crest + clen - 3u, 3u, "\"\"\"")) {
                        marks = 3u;
                    }
                    if (jn >= sizeof(joined)) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    joined[jn++] = (uint8_t)'\n';
                    if (clen - marks > sizeof(joined) - jn) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    for (size_t i = 0u; i < clen - marks; ++i) {
                        joined[jn++] = crest[i];
                    }
                    if (marks != 0u) {
                        closed = 1;
                    }
                    ++lj;
                }
                if (!closed) {
return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                /* THE DOC LAW (the same owner walk the one-line doc
                 * follows): a docstring is a child of the node it
                 * FOLLOWS — the last construct laid at this indent —
                 * except the module's own doc (indent 0, no
                 * construct stands). */
                uint16_t owner = LOWER_NONE;
                if (p->nnodes != 0u) {
                    for (uint16_t k = (uint16_t)(p->nnodes); k > 0u; --k) {
                        node_t *m = &p->nodes[k - 1u];
                        if (m->kind == NODE_DOC || m->kind == NODE_NOTE) {
                            continue;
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
                            if (m->kind == NODE_FIELD || m->kind == NODE_DECL
                                || m->kind == NODE_ASSIGN || m->kind == NODE_IF
                                || m->kind == NODE_ELIF || m->kind == NODE_ELSE
                                || m->kind == NODE_WHILE || m->kind == NODE_MEMBER
                                || m->kind == NODE_REFUSE || m->kind == NODE_RETURN) {
                                continue; /* a body member never owns a doc */
                            }
                            owner = (uint16_t)(k - 1u);
                            break;
                        }
                    }
                }
                /* the module doc: no construct stands yet */
                if (owner == LOWER_NONE && indent == 0u) {
                    /* a second module docstring refuses */
                    for (uint16_t k = 0u; k < p->nnodes; ++k) {
                        if (p->nodes[k].kind == NODE_DOC && p->nodes[k].parent == LOWER_NONE) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                        }
                    }
                    uint16_t doc = node_add(p, NODE_DOC, (uint16_t)li, LOWER_NONE);
                    if (doc == LOWER_NONE) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    if (text_add(p, joined, jn, &p->nodes[doc].text_at) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    p->nodes[doc].text_len = (uint16_t)jn;
                    li = (uint16_t)(lj - 1u); /* past the consumed lines */
                    continue;
                }
                if (owner == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                /* the owner carries at most one doc */
                if (p->nodes[owner].doc != LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                {
                    uint16_t doc = node_add(p, NODE_DOC, (uint16_t)li, owner);
                    if (doc == LOWER_NONE) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    if (text_add(p, joined, jn, &p->nodes[doc].text_at) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    p->nodes[doc].text_len = (uint16_t)jn;
                    p->nodes[owner].doc = doc;
                }
                li = (uint16_t)(lj - 1u); /* past the consumed lines */
                continue;
            }
        }
        if (rest_len >= 6u && spells(rest, 3u, "\"\"\"")
            && spells(rest + rest_len - 3u, 3u, "\"\"\"")) {
            /* THE DOC LAW (the one-line shape — the same owner walk
             * the multi-line branch runs): a docstring is a child
             * of the node it FOLLOWS; the module's own doc when no
             * construct stands. One doc per node. */
            uint16_t owner = LOWER_NONE;
            if (p->nnodes != 0u) {
                for (uint16_t k = (uint16_t)(p->nnodes); k > 0u; --k) {
                    node_t *m = &p->nodes[k - 1u];
                    if (m->kind == NODE_DOC || m->kind == NODE_NOTE) {
                        continue;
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
                        if (m->kind == NODE_FIELD || m->kind == NODE_DECL
                            || m->kind == NODE_ASSIGN || m->kind == NODE_IF
                            || m->kind == NODE_ELIF || m->kind == NODE_ELSE
                            || m->kind == NODE_WHILE || m->kind == NODE_MEMBER
                            || m->kind == NODE_REFUSE || m->kind == NODE_RETURN) {
                            continue; /* a body member never owns a doc */
                        }
                        owner = (uint16_t)(k - 1u);
                        break;
                    }
                }
            }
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
            if (p->nodes[owner].doc != LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            {
                uint16_t doc = node_add(p, NODE_DOC, (uint16_t)li, owner);
                if (doc == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                if (text_add(p, rest + 3u, rest_len - 6u, &p->nodes[doc].text_at) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[doc].text_len = (uint16_t)(rest_len - 6u);
                p->nodes[owner].doc = doc;
            }
            continue;
        }
        if (rest_len >= 3u && spells(rest, 3u, "###")) {
            /* ROUND 17 — THE BLOCK NOTE (language.md — the owner's
             * law): `### <first line>` opens the block; a line of
             * only `###` closes it. ONE note object: the payload
             * is the TRIMMED block text (the first line rides the
             * opener's content; leading/trailing blank lines drop;
             * the relative indentation stays as written; a `##`
             * line inside an open block is CONTENT — blocks never
             * nest). An EMPTY block is an empty note (payload 0).
             * The node carries the OPEN line index; the trim and
             * the payload happen at the close. */
            if (open_node != LOWER_NONE) {
    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT; /* notes inside bodies: outside */
            }
            /* the opener: `###` alone (the closer when a block is
             * open — but no block is open here, so an empty
             * block) or `### text` (the block's first line) */
            size_t first_len = rest_len - 3u;
            const uint8_t *first = rest + 3u;
            if (first_len > 0u && first[0] == (uint8_t)' ') {
                ++first;
                --first_len;
            }
            uint16_t note = node_add(p, NODE_BLOCKNOTE, (uint16_t)li, LOWER_NONE);
            if (note == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            /* collect the block lines into one contiguous payload:
             * the opener's first line, then every line until a
             * line whose trimmed content is exactly `###` */
            {
                /* round N1: the block-note payload joins on THIS
                 * call's stack (parse_module never recurses) */
                uint8_t joined[LOWER_MAX_TEXT];
                size_t jn = 0u;
                for (size_t c = 0u; c < first_len; ++c) {
                    if (jn >= sizeof(joined)) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    joined[jn++] = first[c];
                }
                size_t lj = li + 1u;
                int closed = 0;
                while (lj < nlines && !closed) {
                    line_t *cl = &lines[lj];
                    const uint8_t *cline = text + cl->at;
                    size_t clen = cl->len;
                    const uint8_t *crest = cline;
                    /* the closer: a line whose trimmed content is
                     * exactly `###` (leading and trailing
                     * whitespace are presentation) */
                    {
                        size_t ls = 0u;
                        while (ls < clen && crest[ls] == (uint8_t)' ') {
                            ++ls;
                        }
                        size_t tlen = clen;
                        while (tlen > ls && crest[tlen - 1u] == (uint8_t)' ') {
                            --tlen;
                        }
                        if (tlen - ls == 3u && spells(crest + ls, 3u, "###")) {
                            closed = 1;
                            ++lj;
                            continue;
                        }
                    }
                    /* the content line joins VERBATIM (the trim law:
                     * the relative indentation stays as written) */
                    if (jn >= sizeof(joined)) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    joined[jn++] = (uint8_t)'\n';
                    if (clen > sizeof(joined) - jn) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    for (size_t c = 0u; c < clen; ++c) {
                        joined[jn++] = crest[c];
                    }
                    ++lj;
                }
                if (!closed) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                /* THE TRIM LAW: leading/trailing blank lines drop;
                 * the content's relative indentation stays. An
                 * all-blank block is an empty note (payload 0) */
                size_t start_at = 0u;
                while (start_at < jn) {
                    /* a blank line at the head: up to the first \n */
                    size_t nl = start_at;
                    while (nl < jn && joined[nl] != (uint8_t)'\n') {
                        /* blank means only spaces */
                        if (joined[nl] != (uint8_t)' ') {
                            break;
                        }
                        ++nl;
                    }
                    if (nl < jn && joined[nl] == (uint8_t)'\n') {
                        start_at = nl + 1u;
                        continue;
                    }
                    break;
                }
                size_t end_at = jn;
                while (end_at > start_at) {
                    size_t nl = end_at;
                    while (nl > start_at && joined[nl - 1u] != (uint8_t)'\n'
                           && joined[nl - 1u] != (uint8_t)' ') {
                        break; /* a content byte: stop */
                    }
                    /* walk back over a trailing blank line */
                    size_t back = end_at;
                    int only_blank = 1;
                    size_t ls = back;
                    while (ls > start_at && joined[ls - 1u] != (uint8_t)'\n') {
                        if (joined[ls - 1u] != (uint8_t)' ') {
                            only_blank = 0;
                        }
                        --ls;
                    }
                    if (ls > start_at && joined[ls - 1u] == (uint8_t)'\n' && only_blank) {
                        end_at = ls - 1u;
                        continue;
                    }
                    break;
                }
                if (text_add(p, joined + start_at, end_at - start_at, &p->nodes[note].text_at)
                    != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[note].text_len = (uint16_t)(end_at - start_at);
                (void)start_at;
                li = (uint16_t)(lj - 1u); /* past the consumed lines */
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
            if (open_stack_n < LOWER_MAX_NESTING) {
                open_stack_node[open_stack_n] = st;
                open_stack_kind[open_stack_n] = NODE_STRUCT;
                open_stack_indent[open_stack_n] = 1u;
                ++open_stack_n;
            }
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
                int head_rc = def_head_parse(
                    p, head, head_len, &ret, &name, params, &nparams, &recursion
                );
                if (head_rc == -2) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TEMPLATE;
                }
                if (head_rc != 0) {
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
            if (open_stack_n < LOWER_MAX_NESTING) {
                open_stack_node[open_stack_n] = def;
                open_stack_kind[open_stack_n] = NODE_DEF;
                open_stack_indent[open_stack_n] = 1u;
                ++open_stack_n;
            }
            continue;
        }

        if (spells(word, wlen, "class") && indent == 0u) {
            /* THE CLASS (round 17): a type Face + Impl + field
             * objects + the nested class defs + the methods —
             * the same family a struct lays, grown: field lines
             * carry markers and defaults, nested `class N:` lays
             * a nested Face under THIS class's Impl (the tree
             * law), `def` lines lay methods (defs under the
             * class). The owner-walk below treats a class like a
             * struct for docs; the build lays type.face =
             * pymergetic.rxf.types.class on the Impl. */
            if (!line_ends_colon(rest, rest_len)) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            /* ROUND IN - THE BASES CLAUSE: `class Name(B1, B2):` -
             * the head walks the raw text (the '(' hugs the name;
             * the word cursor cannot split it), the bases land as
             * a packed name-index list on the node */
            uint16_t cl = LOWER_NONE;
            {
                const uint8_t *head = word + 5u; /* past "class" */
                size_t head_len = rest_len - (size_t)(head - rest);
                size_t hat = 0u;
                while (hat < head_len
                       && (head[hat] == (uint8_t)' ' || head[hat] == (uint8_t)'\t')) {
                    ++hat;
                }
                size_t name_start = hat;
                while (hat < head_len && head[hat] != (uint8_t)'(' && head[hat] != (uint8_t)':'
                       && head[hat] != (uint8_t)' ' && head[hat] != (uint8_t)'\t') {
                    ++hat;
                }
                if (name_start == hat || !is_alpha(head[name_start])) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint16_t bases_at = LOWER_NONE;
                uint16_t nbases = 0u;
                int brc = class_bases_parse(p, head + hat, head_len - hat, &bases_at, &nbases);
                if (brc == -2) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                if (brc != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                cl = node_add(p, NODE_CLASS, (uint16_t)li, LOWER_NONE);
                if (cl == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[cl].name = name_add(p, head + name_start, hat - name_start);
                if (p->nodes[cl].name == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                p->nodes[cl].text_at = bases_at;
                p->nodes[cl].text_len = nbases;
            }
            open_node = cl;
            open_kind = NODE_CLASS;
            body_indent = 1u;
            if (open_stack_n < LOWER_MAX_NESTING) {
                open_stack_node[open_stack_n] = cl;
                open_stack_kind[open_stack_n] = NODE_CLASS;
                open_stack_indent[open_stack_n] = 1u;
                ++open_stack_n;
            }
            continue;
        }
        if (spells(word, wlen, "class") && open_kind != NODE_CLASS) {
            /* a class line outside a class body: the round 16
             * refusal (a nested class inside a class body walks
             * the class-body arm above) */
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_CLASS;
        }
        if (spells(word, wlen, "enum") && indent == 0u) {
            /* enum NAME: — the members ride the body (NAME = NUMBER) */
            if (!line_ends_colon(rest, rest_len)) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            if (!words_next(&w, &word, &wlen) || words_next(&w, &word, &wlen)) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            if (wlen > 1u && word[wlen - 1u] == (uint8_t)':') {
                --wlen;
            }
            if (!is_alpha(word[0])) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            uint16_t en = node_add(p, NODE_ENUM, (uint16_t)li, LOWER_NONE);
            if (en == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            p->nodes[en].name = name_add(p, word, wlen);
            if (p->nodes[en].name == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            open_node = en;
            open_kind = NODE_ENUM;
            body_indent = 1u;
            if (open_stack_n < LOWER_MAX_NESTING) {
                open_stack_node[open_stack_n] = en;
                open_stack_kind[open_stack_n] = NODE_ENUM;
                open_stack_indent[open_stack_n] = 1u;
                ++open_stack_n;
            }
            continue;
        }
        if (wlen >= 3u && wlen < LOWER_MAX_NAME && starts_with(word, wlen, "Fn<")) {
            /* THE BARE FN BINDING: Fn<SIG> NAME = DEF_NAME — the
             * Fn template spelling in a VALUE position (lower.h:
             * the binding, never an instantiation). The SIG
             * rides the line as presentation; the payload names
             * the bound def's Face. */
            size_t close = 0u;
            int closed = 0;
            for (size_t i = 3u; i < wlen; ++i) {
                if (word[i] == (uint8_t)'>') {
                    close = i;
                    closed = 1;
                    break;
                }
            }
            if (!closed) {
                /* the '>' may hug a space: Fn<u16(Packet)> splits
                 * as words Fn<u16(Packet)> — one word when no
                 * spaces; with spaces the spelling refuses (the
                 * canonical form hugs the signature) */
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TEMPLATE;
            }
            (void)close;
            if (!words_next(&w, &word, &wlen) || !is_alpha(word[0])) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            uint16_t fb = node_add(p, NODE_FNBIND, (uint16_t)li, LOWER_NONE);
            if (fb == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            p->nodes[fb].name = name_add(p, word, wlen);
            if (p->nodes[fb].name == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            if (!words_next(&w, &word, &wlen) || wlen != 1u || word[0] != (uint8_t)'='
                || !words_next(&w, &word, &wlen) || !is_alpha(word[0])
                || words_next(&w, &word, &wlen)) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            p->nodes[fb].rhs = name_add(p, word, wlen);
            if (p->nodes[fb].rhs == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            continue;
        }

        if (open_kind == NODE_ENUM && indent == body_indent) {
            /* NAME = NUMBER — the member (a named value object
             * under the enum's Impl) */
            if (!is_alpha(word[0])) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            if (!words_next(&w, &word, &wlen) || wlen != 1u || word[0] != (uint8_t)'=') {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            if (!words_next(&w, &word, &wlen)) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
            }
            uint16_t mb = node_add(p, NODE_MEMBER, (uint16_t)li, open_node);
            if (mb == LOWER_NONE) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            /* strip the trailing comma when the members hug one */
            {
                size_t vl = wlen;
                if (vl > 1u && word[vl - 1u] == (uint8_t)',') {
                    --vl;
                }
                if (number_of(word, vl, &p->nodes[mb].value) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
            }
            if (words_next(&w, &word, &wlen)) {
                /* a trailing comma alone: skip it */
                if (!(wlen == 1u && word[0] == (uint8_t)',')) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
            }
            /* the member name: the FIRST word of the line */
            {
                words_t mw = {rest, rest_len, 0u};
                const uint8_t *nm = 0;
                size_t nl = 0u;
                if (!words_next(&mw, &nm, &nl) || !is_alpha(nm[0])) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                p->nodes[mb].name = name_add(p, nm, nl);
                if (p->nodes[mb].name == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
            }
            continue;
        }

        if (open_kind == NODE_CLASS) {
            /* THE CLASS BODY — four line shapes:
             *   [markers] TYPE NAME [= default]   a field (the
             *     markers const/static/weak ride the field node,
             *     the default lowers as the class frame's literal
             *     word; a nested class type or a template spelling
             *     resolves at build time through the module)
             *   class NAME:                        a NESTED class
             *     (the tree law: a nested definition is a node —
             *     the child class node hangs under the OUTER
             *     class node; its body walks with the SAME rule
             *     one indent deeper)
             *   def ...:                          a method (a def
             *     under the class node — the build lays the
             *     method Face + Impl under the CLASS's Impl)
             *   a docstring                        the class's doc
             * A class body never carries statements: the walk
             * falls to the refuse tail for anything else. */
            if (spells(word, wlen, "class")) {
                /* the nested class: same head parse, parent = the
                 * outer class node. ROUND IN - the bases clause
                 * rides here too (a nested class may base). */
                if (!line_ends_colon(rest, rest_len)) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint16_t cl = LOWER_NONE;
                {
                    const uint8_t *head = word + 5u; /* past "class" */
                    size_t head_len = rest_len - (size_t)(head - rest);
                    size_t hat = 0u;
                    while (hat < head_len
                           && (head[hat] == (uint8_t)' ' || head[hat] == (uint8_t)'\t')) {
                        ++hat;
                    }
                    size_t name_start = hat;
                    while (hat < head_len && head[hat] != (uint8_t)'('
                           && head[hat] != (uint8_t)':' && head[hat] != (uint8_t)' '
                           && head[hat] != (uint8_t)'\t') {
                        ++hat;
                    }
                    if (name_start == hat || !is_alpha(head[name_start])) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    }
                    uint16_t bases_at = LOWER_NONE;
                    uint16_t nbases = 0u;
                    int brc =
                        class_bases_parse(p, head + hat, head_len - hat, &bases_at, &nbases);
                    if (brc == -2) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    if (brc != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    }
                    cl = node_add(p, NODE_CLASS, (uint16_t)li, open_node);
                    if (cl == LOWER_NONE) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    p->nodes[cl].name = name_add(p, head + name_start, hat - name_start);
                    if (p->nodes[cl].name == LOWER_NONE) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    }
                    p->nodes[cl].text_at = bases_at;
                    p->nodes[cl].text_len = nbases;
                }
                open_node = cl;
                body_indent = (uint16_t)(indent + 1u);
                /* the nesting push (the open stack): the outer
                 * class's body resumes when a line at ITS indent
                 * arrives */
                if (open_stack_n < LOWER_MAX_NESTING) {
                    open_stack_node[open_stack_n] = cl;
                    open_stack_kind[open_stack_n] = NODE_CLASS;
                    open_stack_indent[open_stack_n] = body_indent;
                    ++open_stack_n;
                }
                continue;
            }
            if (spells(word, wlen, "def")) {
                /* the method: the def head parse, the node hangs
                 * under the class node; `self` types to the class
                 * Face at build time (the method's param frames
                 * pin the type through the module's children) */
                if (!line_ends_colon(rest, rest_len)) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint16_t ret = LOWER_NONE;
                uint16_t name = LOWER_NONE;
                param_t params[LOWER_MAX_PARAMS];
                unsigned nparams = 0u;
                uint64_t recursion = LOWER_NONE;
                {
                    size_t def_word_len = wlen; /* == 3 */
                    const uint8_t *head = word + def_word_len;
                    size_t head_len = rest_len - (size_t)(head - rest);
                    int head_rc = def_head_parse(
                        p, head, head_len, &ret, &name, params, &nparams, &recursion
                    );
                    if (head_rc == -2) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TEMPLATE;
                    }
                    if (head_rc != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    }
                }
                uint16_t def = node_add(p, NODE_DEF, (uint16_t)li, open_node);
                if (def == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[def].name = name;
                p->nodes[def].type = ret;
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
                body_indent = (uint16_t)(indent + 1u);
                if (open_stack_n < LOWER_MAX_NESTING) {
                    open_stack_node[open_stack_n] = def;
                    open_stack_kind[open_stack_n] = NODE_DEF;
                    open_stack_indent[open_stack_n] = body_indent;
                    ++open_stack_n;
                }
                continue;
            }
            if (indent == body_indent) {
                /* the field line: [markers] TYPE NAME [= EXPR] —
                 * the markers spell one per word in front; the
                 * default folds as the CLASS FRAME's word (a
                 * number literal, none, or a name this round;
                 * the general expression default is the later
                 * round — the constructor-as-make law only needs
                 * the word) */
                unsigned marker = 0u;
                for (;;) {
                    if (spells(word, wlen, "const")) {
                        marker |= 1u;
                    } else if (spells(word, wlen, "static")) {
                        marker |= 2u;
                    } else if (spells(word, wlen, "weak")) {
                        marker |= 4u;
                    } else {
                        break;
                    }
                    if (!words_next(&w, &word, &wlen)) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    }
                }
                const uint8_t *type = word;
                size_t tlen = wlen;
                if (!words_next(&w, &word, &wlen) || !is_alpha(word[0])) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint16_t fld = node_add(p, NODE_FIELD, (uint16_t)li, open_node);
                if (fld == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[fld].type = name_add(p, type, tlen);
                p->nodes[fld].name = name_add(p, word, wlen);
                p->nodes[fld].scalar = 0u;
                if (p->nodes[fld].type == LOWER_NONE || p->nodes[fld].name == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                p->nodes[fld].cond_op = (uint8_t)marker;
                /* the default: `= EXPR` — a NUMBER or `none` or a
                 * NAME (a module const); the word rides the field
                 * node's value; the build lays the class frame's
                 * default word from it */
                {
                    words_t dw = w;
                    const uint8_t *eqw = 0;
                    size_t eql = 0u;
                    if (words_next(&dw, &eqw, &eql) && eql == 1u && eqw[0] == (uint8_t)'=') {
                        const uint8_t *valw = 0;
                        size_t vall = 0u;
                        if (!words_next(&dw, &valw, &vall) || words_next(&dw, &eqw, &eql)) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                        }
                        if (spells(valw, vall, "none")) {
                            p->nodes[fld].value = 0u;
                            p->nodes[fld].rhs = name_add(p, valw, vall);
                        } else if (number_of(valw, vall, &p->nodes[fld].value) == 0) {
                            p->nodes[fld].rhs = LOWER_NONE;
                        } else if (is_alpha(valw[0])) {
                            p->nodes[fld].value = 0u;
                            p->nodes[fld].rhs = name_add(p, valw, vall);
                        } else {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                        }
                    }
                }
                continue;
            }
            /* a line inside a field's default or past the body:
             * the walk falls through to the refuse tail */
            if (indent > body_indent) {
                continue; /* a field's continuation: presentation this round */
            }
    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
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
            if (spells(word, wlen, "def")) {
                /* round 17 — THE NESTED DEF (language.md: a
                 * nested definition is a node, not a closure):
                 * `def u32 span(Packet q):` inside a method body
                 * — the def head parse, the node hangs under the
                 * OUTER def node; the outer def's build pre-mints
                 * its Face (the id order) and the nested build
                 * lays its Face under the OUTER's Impl when its
                 * node walks PASS 1. */
                if (!line_ends_colon(rest, rest_len)) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint16_t ret = LOWER_NONE;
                uint16_t name = LOWER_NONE;
                param_t params[LOWER_MAX_PARAMS];
                unsigned nparams = 0u;
                uint64_t recursion = LOWER_NONE;
                {
                    size_t def_word_len = wlen; /* == 3 */
                    const uint8_t *head = word + def_word_len;
                    size_t head_len = rest_len - (size_t)(head - rest);
                    int head_rc = def_head_parse(
                        p, head, head_len, &ret, &name, params, &nparams, &recursion
                    );
                    if (head_rc == -2) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TEMPLATE;
                    }
                    if (head_rc != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    }
                }
                uint16_t ndef = node_add(p, NODE_DEF, (uint16_t)li, open_node);
                if (ndef == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[ndef].name = name;
                p->nodes[ndef].type = ret;
                p->nodes[ndef].value =
                    (recursion == LOWER_NONE)
                        ? PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_NONE
                        : recursion;
                p->nodes[ndef].nparams = (uint8_t)nparams;
                p->nodes[ndef].body_start = LOWER_NONE;
                p->nodes[ndef].body_end = LOWER_NONE;
                for (unsigned i2 = 0u; i2 < nparams; ++i2) {
                    uint16_t pn = node_add(p, NODE_DECL, (uint16_t)li, ndef);
                    if (pn == LOWER_NONE) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    }
                    p->nodes[pn].type = params[i2].type;
                    p->nodes[pn].name = params[i2].name;
                    p->nodes[pn].scalar = LOWER_PARAM_MARK;
                }
                /* the nested def's body: the walk descends (the
                 * stack push); the outer def's body resumes when
                 * a line at ITS indent arrives */
                {
                    uint16_t save_node = open_node;
                    (void)save_node;
                    open_node = ndef;
                    open_kind = NODE_DEF;
                    body_indent = (uint16_t)(indent + 1u);
                    if (open_stack_n < LOWER_MAX_NESTING) {
                        open_stack_node[open_stack_n] = ndef;
                        open_stack_kind[open_stack_n] = NODE_DEF;
                        open_stack_indent[open_stack_n] = body_indent;
                        ++open_stack_n;
                    }
                }
                continue;
            }
            if (spells(word, wlen, "if") || spells(word, wlen, "elif")) {
                /* the head: EXPR ':' — the colon may hug the last
                 * word; strip it from the working length */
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
                uint16_t nd = node_add(
                    p, spells(word, wlen, "if") ? NODE_IF : NODE_ELIF, (uint16_t)li, open_node
                );
                if (nd == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[nd].body_start = LOWER_NONE;
                p->nodes[nd].body_end = LOWER_NONE;
                /* the condition's expression tokens (postfix) — the
                 * expression text sits after the head word, before
                 * the colon: rest + wlen .. head_len */
                if (expr_postfix(
                        p, rest + wlen, head_len - wlen, &p->nodes[nd]
                    )
                    != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                continue;
            }
            if (spells(word, wlen, "else") || (wlen == 5u && starts_with(word, wlen, "else")
                                               && word[4u] == (uint8_t)':')) {
                /* else: — the chain's last arm. ROUND 18 — THE
                 * COLON HUG: the head word may carry its colon
                 * (`else:` — the same hug if/elif/while strip);
                 * the round-16 reader demanded the bare spelling
                 * and no text could spell it (the colon rode the
                 * word) — the honest fix, the selfhost's else
                 * arms lower now. Nothing may follow the colon. */
                words_t cw = w;
                if (wlen == 5u) {
                    /* the colon rode the head word: consume it
                     * and re-point the cursor past the line */
                    cw.at = w.len;
                }
                const uint8_t *pw = 0;
                size_t plen = 0u;
                if (words_next(&cw, &pw, &plen)) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                uint16_t nd = node_add(p, NODE_ELSE, (uint16_t)li, open_node);
                if (nd == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[nd].body_start = LOWER_NONE;
                p->nodes[nd].body_end = LOWER_NONE;
                continue;
            }
            if (spells(word, wlen, "while")) {
                /* while EXPR: — the loop; the exit IS a branch
                 * back (flow.md) — the builder lays the condition,
                 * the branch, the body, the jump back */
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
                uint16_t nd = node_add(p, NODE_WHILE, (uint16_t)li, open_node);
                if (nd == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                p->nodes[nd].body_start = LOWER_NONE;
                p->nodes[nd].body_end = LOWER_NONE;
                if (expr_postfix(p, rest + wlen, head_len - wlen, &p->nodes[nd]) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                continue;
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
                /* return EXPR — a path, a number, a call, or a
                 * full arithmetic expression (checksum's
                 * sum2 * 256 + sum1) */
                uint16_t nd = node_add(p, NODE_RETURN, (uint16_t)li, open_node);
                if (nd == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                /* the answer expression: the text after `return` */
                if (expr_postfix(p, rest + wlen, rest_len - wlen, &p->nodes[nd]) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                continue;
            }

            /* DECL or ASSIGN: the = decides (compound ops too:
             * +=, -= ride as DECL-style assignments) */
            size_t eq_at = 0u;
            int has_eq = 0;
            int compound = 0; /* 1: +=, 2: -= */
            for (size_t i = 0u; i < rest_len; ++i) {
                if (rest[i] == (uint8_t)'=') {
                    if (i > 0u && (rest[i - 1u] == (uint8_t)'+' || rest[i - 1u] == (uint8_t)'-')) {
                        compound = (rest[i - 1u] == (uint8_t)'+') ? 1 : 2;
                        eq_at = i - 1u;
                    } else {
                        eq_at = i;
                    }
                    has_eq = 1;
                    break;
                }
            }
            if (!has_eq) {
                /* round 17 — THE EXPRESSION STATEMENT: a bare
                 * call line (f(q), self.swap(p)) — the whole
                 * line folds as an expression, the answer
                 * drops. The method call rides the live bind
                 * with `self` as the argv's first word (the
                 * argv bind covers self — flow.md). */
                uint16_t nd = node_add(p, NODE_EXPRSTMT, (uint16_t)li, open_node);
                if (nd == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                if (expr_postfix(p, rest, rest_len, &p->nodes[nd]) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                continue;
            }
            {
                int continue_ = 0;
                /* the target: NAME, NAME.ATTR or NAME.ATTR.ATTR2
                 * (self.stats.seen) — spelled before the = */
                words_t lw = {rest, eq_at, 0u};
                const uint8_t *tgt = 0;
                size_t tlen = 0u;
                if (!words_next(&lw, &tgt, &tlen) || tlen == 0u) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                }
                /* the leading TYPE word when the target has no
                 * dot: `u32 tmp = ...` is a DECL (a new local),
                 * `sum1 = ...` an ASSIGN — the dot decides, then
                 * the two-word shape */
                size_t ndots = 0u;
                for (size_t i = 0u; i < tlen; ++i) {
                    if (tgt[i] == (uint8_t)'.') {
                        ++ndots;
                    }
                }
                int is_decl = 0;
                if (ndots == 0u) {
                    /* `TYPE NAME` (two words) is a DECL; `NAME =`
                     * (one word) is an ASSIGN of a local */
                    words_t probe2 = {rest, eq_at, 0u};
                    const uint8_t *w1 = 0;
                    size_t l1 = 0u;
                    const uint8_t *w2 = 0;
                    size_t l2 = 0u;
                    if (!words_next(&probe2, &w1, &l1)) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    }
                    if (words_next(&probe2, &w2, &l2)) {
                        is_decl = 1; /* TYPE NAME = */
                    } else if (compound != 0) {
                        /* `round += 1` — a compound assign on a local */
                        is_decl = 0;
                    } else {
                        is_decl = 0; /* NAME = EXPR (a bare assign) */
                    }
                } else {
                    is_decl = 0; /* NAME.ATTR = / NAME.ATTR.ATTR2 = */
                }
                uint16_t nd = node_add(
                    p, is_decl ? NODE_DECL : NODE_ASSIGN, (uint16_t)li, open_node
                );
                if (nd == LOWER_NONE) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                }
                node_t *n = &p->nodes[nd];
                if (is_decl) {
                    /* TYPE NAME = — the two words spelled before
                     * the '=' (re-read from the target's start) */
                    words_t tw = {rest, eq_at, 0u};
                    const uint8_t *type_w = 0;
                    size_t type_len = 0u;
                    const uint8_t *name_w = 0;
                    size_t name_len = 0u;
                    if (!words_next(&tw, &type_w, &type_len) || !words_next(&tw, &name_w, &name_len)
                        || type_len == 0u || name_len == 0u) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    }
                    n->type = name_add(p, type_w, type_len);
                    n->name = name_add(p, name_w, name_len);
                    if (n->type == LOWER_NONE || n->name == LOWER_NONE) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    }
                } else {
                    /* the target path: up to two dots */
                    size_t d1 = 0u;
                    size_t d2 = 0u;
                    unsigned di = 0u;
                    for (size_t i = 0u; i < tlen; ++i) {
                        if (tgt[i] == (uint8_t)'.') {
                            if (di == 0u) {
                                d1 = i;
                            } else {
                                d2 = i;
                            }
                            ++di;
                        }
                    }
                    if (di == 0u) {
                        /* a bare local target: `round += 1` */
                        n->base = name_add(p, tgt, tlen);
                        if (n->base == LOWER_NONE) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                        }
                    } else if (di > 2u || d1 == 0u || d1 + 1u >= tlen) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                    } else {
                        n->base = name_add(p, tgt, d1);
                        if (n->base == LOWER_NONE) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                        }
                        if (di == 1u) {
                            n->attr = name_add(p, tgt + d1 + 1u, tlen - d1 - 1u);
                            if (n->attr == LOWER_NONE) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                            }
                        } else {
                            if (d2 == d1 + 1u || d2 + 1u >= tlen) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                            }
                            n->attr = name_add(p, tgt + d1 + 1u, d2 - d1 - 1u);
                            n->attr2 = name_add(p, tgt + d2 + 1u, tlen - d2 - 1u);
                            if (n->attr == LOWER_NONE || n->attr2 == LOWER_NONE) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                            }
                        }
                    }
                }
                /* the RHS expression (postfix tokens); compound
                 * ops fold the target read in front (a += 1 is
                 * a = a + 1) */
                {
                    /* the RHS text: after the = (or the +=) */
                    const uint8_t *rhs = rest + eq_at + (compound ? 2u : 1u);
                    size_t rhs_len = rest_len - eq_at - (compound ? 2u : 1u);
                    /* the token range starts now (the compound fold's
                     * tokens ride first, the RHS's after) */
                    p->nodes[nd].expr_at = p->netoks;
                    if (compound != 0) {
                        /* THE COMPOUND FOLD (postfix): the target's
                         * path first, the RHS's tokens next, the OP
                         * LAST — `round += 1` folds round, 1, + */
                        if (etok_add(p, ETOK_PATH, n->base, n->attr, n->attr2, 0u, 0) != 0) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                        }
                        ++p->nodes[nd].expr_len;
                        if (expr_postfix(p, rhs, rhs_len, &p->nodes[nd]) != 0) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                        }
                        if (etok_add(
                                p, ETOK_OP,
                                name_add(
                                    p,
                                    (const uint8_t *)(compound == 1 ? "+" : "-"),
                                    1u
                                ),
                                LOWER_NONE, LOWER_NONE, 0u, 0
                            )
                            != 0) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                        }
                        ++p->nodes[nd].expr_len;
                        continue_ = 1;
                    } else {
                        if (expr_postfix(p, rhs, rhs_len, &p->nodes[nd]) != 0) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX;
                        }
                    }
                    (void)continue_;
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
        if (n->kind == NODE_STRUCT || n->kind == NODE_DEF || n->kind == NODE_ENUM
            || n->kind == NODE_CLASS) {
            uint16_t first = LOWER_NONE;
            uint16_t last = LOWER_NONE;
            for (uint16_t j = (uint16_t)(i + 1u); j < p->nnodes; ++j) {
                node_t *m = &p->nodes[j];
                if (m->parent != i) {
                    if (first != LOWER_NONE) {
                        /* round 17 — the nesting law: the members of
                         * a CHILD construct (a nested class's
                         * fields, a nested def's statements) do not
                         * end the outer body; only a node of
                         * another construct does. The honest walk:
                         * skip past the child's subtree (its own
                         * nodes hang under IT, the parent chain
                         * crosses i's children) and keep the range
                         * open — the walk below still filters by
                         * parent == i. */
                        if (n->kind == NODE_CLASS || n->kind == NODE_DEF) {
                            continue;
                        }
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
    /* the block ranges: IF/ELIF/ELSE/WHILE own the statement
     * nodes that follow them at a DEEPER indent, until the next
     * block head of the same def at the same or shallower indent.
     * The walk reads the LINES' indents (the block law). */
    for (uint16_t i = 0u; i < p->nnodes; ++i) {
        node_t *n = &p->nodes[i];
        if (n->kind != NODE_IF && n->kind != NODE_ELIF && n->kind != NODE_ELSE
            && n->kind != NODE_WHILE) {
            continue;
        }
        line_t *nl = &lines[n->line];
        size_t ni = 0u;
        while (ni < nl->len && text[nl->at + ni] == (uint8_t)' ') {
            ++ni;
        }
        uint16_t n_indent = (uint16_t)(ni / 4u);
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
            line_t *ml = &lines[m->line];
            size_t mi = 0u;
            while (mi < ml->len && text[ml->at + mi] == (uint8_t)' ') {
                ++mi;
            }
            uint16_t m_indent = (uint16_t)(mi / 4u);
            if (m->kind == NODE_IF || m->kind == NODE_ELIF || m->kind == NODE_ELSE
                || m->kind == NODE_WHILE) {
                /* ROUND 20 — THE NESTED BLOCK HEAD: a block head
                 * at a DEEPER indent than this head is a NESTED
                 * if/while of THIS arm's body (the round-19
                 * break dropped it — the outer arm's body laid
                 * EMPTY, the nested head then lowered as a
                 * chain sibling, and the composed translator's
                 * own close paths vanished: the c=34 stall of
                 * language.md's round-19 cut, root-caused here).
                 * A head at the SAME indent (the chain's elif/
                 * else, a sibling loop) or shallower still ends
                 * the block exactly as before. */
                if (m_indent <= n_indent) {
                    break; /* a sibling block head ends the block */
                }
                /* deeper: the nested head belongs to the body —
                 * the range walk joins it; the inner block's own
                 * range walk lays ITS body, block_emit's inner
                 * walk runs it */
                if (first == LOWER_NONE) {
                    first = j;
                }
                last = (uint16_t)(j + 1u);
                continue;
            }
            if (m_indent <= n_indent) {
                break; /* the block's body sits deeper only */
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
    /* the make/write scratch (round N1 — the floor goes
     * reentrant): one object at a time, per lowering, on the
     * build's own room; the door's callers each own their build
     * state, two lowerings race nothing. ROUND 18 grew it for
     * the composed Impl payloads. ROUND 19 — THE PAIR-TABLE
     * GROWTH: the door's own ring growth lays a table OBJECT
     * (the K1 doubling law) — the seed's 2048-pair root fills
     * at ~1550 objects, the grown 4096-pair table is a 64 KiB
     * object, the next 8192-pair one 128 KiB: the scratch holds
     * the largest single object the door lays (the doubling
     * cap's worst case + the words). */
    uint8_t buf[139264];
    /* ROUND CH — THE CIRCLE'S CURSOR: the id of the newest minted
     * object (the last id_mint answer — the threading's anchor).
     * The lay doors write the circle words (identity.prev/next)
     * through it; 0 means the root itself is the newest (the
     * pre-lay shape — lower.c is handed a band whose builder
     * already threaded its own objects). */
    uint64_t circle_last;
    int circle_on;
} build_t;

/* the root's pair append (edition.make's law: what lands must
 * resolve immediately) */
static int pair_grow_append(
    build_t *b, size_t tail_off, uint64_t tail_size, uint64_t id, size_t off
);
static int id_mint(build_t *b, uint64_t *out_id);
static int obj_lay(build_t *b, pymergetic_rxf_intrinsic_core_make_t *spec, size_t *out_off);
static void len_empty(pymergetic_rxf_intrinsic_core_make_len_t *len);

/* ROUND 18 — THE MULTI-TABLE APPEND (id-index.md — How the tables
 * grow): the root's pair table saturates honestly at its own size
 * (the seed's K1 root holds 2048); the overflow rides the SECOND and
 * further alloc objects of the ring — the same law band.save grows
 * by. The lowering of the translator's own sources (the selfhost
 * round) lays ~1600 objects onto a seed band already carrying ~495:
 * the root alone cannot name them. The append walks the ring to the
 * tail table (each table's own pair rides its own payload — the
 * save's law), fills it, and when the tail is full it GROWS the ring:
 * a new alloc object at the frontier, twice the tail's size (the
 * doubling law), its own pair first, the ring's prev/next words
 * closed (absolute offsets — the K1 save shape). The growth mirrors
 * save.c's plan; the writer keeps its own mint frontier, so the
 * new table mints through index.mint (a root edit — the world.mint
 * word, under the caller's lock like every mint). */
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
    /* the ring walk: the root first, then index.next until a table
     * with room (or the ring closes on the root — the growth) */
    size_t table_off = 0u;
    uint64_t count = 0u;
    uint64_t size = 0u;
    for (;;) {
        pymergetic_rxf_intrinsic_core_layout_t table;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(b->band, table_off), &table
            )
            != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(b->band, table_off), 2u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, &count
            )
            != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(b->band, table_off), 2u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, &size
            )
            != 0) {
            return -1;
        }
        if (count < size) {
            break; /* this table has room */
        }
        /* the next table in the ring */
        uint64_t next = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(b->band, table_off), 2u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, &next
            )
            != 0) {
            return -1;
        }
        if (next == 0u && table_off != 0u) {
            return -1; /* a tail without a next word cannot close */
        }
        if (next == 0u || (size_t)next == table_off) {
            /* the ring closed: the tail is full — GROW (the law
             * above) */
            return pair_grow_append(b, table_off, size, id, off);
        }
        table_off = (size_t)next;
    }
    size_t pair = 0u;
    {
        pymergetic_rxf_intrinsic_core_layout_t table;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(b->band, table_off), &table
            )
            != 0) {
            return -1;
        }
        pair = table_off + table.payload_off + 16u * (size_t)count;
        if (pair + 16u > table_off + table.total_len) {
            return -1;
        }
    }
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(b->band, pair), 8u, id
    );
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(b->band, pair + 8u), 8u, (uint64_t)off
    );
    return pymergetic_rxf_intrinsic_core_word_set(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(b->band, table_off), 2u,
        PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, count + 1u
    );
}

/* the growth: lay the next table at the caller's frontier, twice the
 * tail's size, and append the pair into it (the K1 doubling law). */
static int pair_grow_append(
    build_t *b, size_t tail_off, uint64_t tail_size, uint64_t id, size_t off
) {
    if (tail_size >= (1u << 19)) {
        return -1; /* the honest cap this door grows by (512K pairs) */
    }
    uint64_t next_size = tail_size * 2u;
    /* the new table object: identity (the circle words included —
     * round CH, threaded like every laid object) + the four index
     * words, the pair room as payload (zeroed by make) */
    uint64_t tid = 0u;
    if (id_mint(b, &tid) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_make_t spec;
    len_empty(&spec.len);
    spec.len.payload_long = 1u;
    spec.len.payload_bytes = (size_t)next_size * 16u;
    unsigned w = 0u;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    spec.words[w].value = tid;
    ++w;
    /* ROUND CH — the circle words on the growth table too (the
     * threading is obj_lay's own pass; this object bypasses it —
     * the scratch cannot hold it — so the words are threaded HERE) */
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
    spec.words[w].value = b->circle_on ? b->circle_last : tid;
    ++w;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
    spec.words[w].value = 0u; /* the open end until the next lay */
    ++w;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE;
    spec.words[w].value = next_size;
    ++w;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT;
    spec.words[w].value = 0u;
    ++w;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV;
    spec.words[w].value = (uint64_t)tail_off;
    ++w;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT;
    spec.words[w].value = 0u; /* the tail: the ring closes on the root */
    ++w;
    spec.nwords = w;
    spec.pairs = 0;
    spec.pairs_bytes = 0u;
    /* the table is far bigger than the build's object scratch
     * (a 4096-pair table is 64 KiB): measure, write STRAIGHT to
     * the fresh space at the frontier (band.write's law), and
     * mint the pair by hand — the honest writer path for the one
     * object that never fits the scratch. */
    size_t tlen = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &tlen) != 0) {
        return -1;
    }
    if (tlen > b->band_len - *b->io_frontier) {
        return -1; /* the room is missing for the table */
    }
    size_t toff = *b->io_frontier;
    if (pymergetic_rxf_intrinsic_core_make_write(
            &spec, pymergetic_rxf_intrinsic_core_ptr_add_mut(b->band, toff), tlen
        )
        != 0) {
        return -1;
    }
    *b->io_frontier = toff + tlen;
    /* the new table's next SELF-LOOPS (the tail's mark: the ring
     * walk's growth trigger — `next == table_off` — fires when this
     * table fills; a zero next at a non-root table reads as a broken
     * tail and refuses. ROUND 19: the translator's own lowering
     * crosses THREE tables — the second growth refused until the
     * loop closed on itself). */
    if (pymergetic_rxf_intrinsic_core_word_set(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(b->band, toff), 2u,
            PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, (uint64_t)toff
        )
        != 0) {
        return -1;
    }
    /* the tail's next names the new table; the root's prev names it
     * (the ring closes root <-> tail through the new table) */
    if (pymergetic_rxf_intrinsic_core_word_set(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(b->band, tail_off), 2u,
            PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, (uint64_t)toff
        )
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            b->band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV,
            (uint64_t)toff
        )
        != 0) {
        return -1;
    }
    /* the new table's own pair + the caller's pair */
    pymergetic_rxf_intrinsic_core_layout_t table;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(b->band, toff), &table
        )
        != 0) {
        return -1;
    }
    size_t pair = toff + table.payload_off;
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(b->band, pair), 8u, tid
    );
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(b->band, pair + 8u), 8u, (uint64_t)toff
    );
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(b->band, pair + 16u), 8u, id
    );
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(b->band, pair + 24u), 8u, (uint64_t)off
    );
    return pymergetic_rxf_intrinsic_core_word_set(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(b->band, toff), 2u,
        PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 2u
    );
}

static int id_mint(build_t *b, uint64_t *out_id) {
    return pymergetic_rxf_intrinsic_index_mint(b->band, b->band_len, out_id);
}

/* lay one object: make into the build's scratch buffer,
 * band.write, the pair. Answers the offset; the spec must carry
 * identity.me. */
static int obj_lay(build_t *b, pymergetic_rxf_intrinsic_core_make_t *spec, size_t *out_off) {
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(spec, &obj_len) != 0) {
        return -1;
    }
    if (obj_len > sizeof(b->buf)) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(spec, b->buf, sizeof(b->buf)) != 0) {
        return -1;
    }
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(
            b->band, b->band_len, b->io_frontier, b->buf, obj_len, &off
        )
        != 0) {
        return -1;
    }
    uint64_t id = 0u;
    {
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (pymergetic_rxf_intrinsic_core_layout_read(b->buf, &lay) != 0) {
            return -1;
        }
        size_t place = 0u;
        if (pymergetic_rxf_intrinsic_core_word_place(
                &lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
            )
            != 0) {
            return -1;
        }
        id = pymergetic_rxf_intrinsic_core_word_read(b->buf + place, 8u);
    }
    if (pair_append(b, id, off) != 0) {
        return -1;
    }
    /* ROUND CH — THE CIRCLE THREADS (identity.md — *The circle*):
     * the object carries the circle words (the spec laid them:
     * every caps-2 spec site gained prev/next — the threading
     * runs HERE, once, at the one place every laid object passes
     * through): the previous newest member's next flips from the
     * root's close to THIS id, and this object's words name the
     * ends — prev the cursor (the newest before it), next the
     * root (the open end until the next lay closes it). The
     * root's own cursor word (its identity.prev) moves to this
     * id in the same window — the same law the mint's own cursor
     * write rides. A build without the circle (a pre-circle root)
     * skips the whole pass: the spec laid no words, the band
     * keeps its old shape exactly. */
    if (b->circle_on != 0) {
        pymergetic_rxf_intrinsic_core_layout_t lay;
        uint8_t c2 = 0u;
        if (pymergetic_rxf_intrinsic_core_layout_read(b->band + off, &lay) != 0) {
            return -1;
        }
        c2 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 2u);
        if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV) != 0u
            && (c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT) != 0u) {
            /* the previous newest member: its next word names this
             * id now (it named the root — the open end — before).
             * A previous member WITHOUT the word (a hand-laid
             * object of the pre-circle shape) keeps its own law:
             * the splice skips it — the honest writer never writes
             * a word the object does not carry. */
            if (b->circle_last != id && b->circle_last != 0u) {
                size_t prev_off = 0u;
                if (pymergetic_rxf_intrinsic_index_lookup(
                        b->band, b->band_len, b->circle_last, &prev_off
                    )
                    == 0) {
                    pymergetic_rxf_intrinsic_core_layout_t prev_lay;
                    if (pymergetic_rxf_intrinsic_core_layout_read(
                            b->band + prev_off, &prev_lay
                        )
                        == 0) {
                        uint8_t pc2 = pymergetic_rxf_intrinsic_core_caps_get(
                            &prev_lay.header, 2u
                        );
                        if ((pc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT)
                            != 0u) {
                            if (pymergetic_rxf_intrinsic_core_word_set(
                                    b->band + prev_off, 2u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT, id
                                )
                                != 0) {
                                return -1;
                            }
                        }
                    }
                }
            }
            /* this object's words: prev the cursor, next the root */
            {
                uint64_t prev_word = (b->circle_last != 0u) ? b->circle_last : 0u;
                if (pymergetic_rxf_intrinsic_core_word_set(
                        b->band + off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV,
                        prev_word
                    )
                    != 0) {
                    return -1;
                }
                if (pymergetic_rxf_intrinsic_core_word_set(
                        b->band + off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT, 0u
                    )
                    != 0) {
                    return -1;
                }
            }
            b->circle_last = id;
        }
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
    /* ROUND CH — the circle words (threaded by obj_lay's pass) */
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
    spec.words[w].value = 0u;
    ++w;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
    spec.words[w].value = 0u;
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
    size_t last_call_at; /* the last CALL step's start (the copy
                          * propagation re-points its result); 0 =
                          * none recorded (the stream is empty) */
    int has_call;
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
    s->last_call_at = s->n;
    s->has_call = 1;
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
    s->last_call_at = s->n;
    s->has_call = 1;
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
    s->last_call_at = s->n;
    s->has_call = 1;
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

static void st_jump(stream_t *s, uint64_t idx) {
    st(s, PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP);
    st(s, idx);
}

/* a call with N arguments (the composed callee or a slot): the
 * argv words ride one per argument, the result names the object
 * the answer lands in */
static void st_calln(
    stream_t *s, uint64_t target, const uint64_t *args, unsigned argc, uint64_t result
) {
    st_mark_slot(s, target);
    s->last_call_at = s->n; /* the copy propagation's anchor */
    s->has_call = 1;
    st(s, PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL);
    st(s, target);
    st(s, (uint64_t)argc);
    for (unsigned i = 0u; i < argc; ++i) {
        st(s, args[i]);
    }
    st(s, result);
}

/* the arithmetic slot of an operator token's spelling */
static int arith_slot_of(const char *op, uint8_t *out) {
    if (op[0] == '+' && op[1] == '\0') {
        *out = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_ADD;
        return 0;
    }
    if (op[0] == '-' && op[1] == '\0') {
        *out = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_SUB;
        return 0;
    }
    if (op[0] == '*' && op[1] == '\0') {
        *out = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_MUL;
        return 0;
    }
    if (op[0] == '/' && op[1] == '\0') {
        *out = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_DIV;
        return 0;
    }
    if (op[0] == '%' && op[1] == '\0') {
        *out = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_MOD;
        return 0;
    }
    return -1;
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
    uint16_t name;     /* the param's TYPE spelling (LOWER_NONE: none) */
    uint16_t type;     /* the param's TYPE spelling (LOWER_NONE: none) */
    uint8_t is_param;  /* 1: a parameter object; 2: a translator INSTANCE (round 17) */
    uint64_t value2;   /* the instance mark's packed arg words (round 17) */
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
    /* round 16 — the tour's module-level facts the bodies read */
    uint64_t enum_faces[LOWER_MAX_SYMBOLS];  /* the enum Face id by the enum's name idx */
    uint64_t member_objs[LOWER_MAX_SYMBOLS];  /* the member VALUE OBJECT id by the member's name idx */
    uint64_t fn_face_ids[LOWER_MAX_SYMBOLS]; /* the def Face id by the def's name idx (the live-bind target) */
    uint64_t fnbind_ids[LOWER_MAX_SYMBOLS];  /* the Fn<> binding object ids (the payload names the Face) */
    /* ROUND LX — the imported CALLEE Faces: a call whose name the
     * module does not define resolves through the IMPORT object
     * of that name (the lay registered the band Face's id in
     * type.face). The composed writer's lay doors are the first
     * riders: mint_pool/band_write call steps whose targets are
     * the DOORS' OWN Face ids — the staging bridge's stub defs
     * retired with the round. */
    uint64_t import_face[LOWER_MAX_SYMBOLS]; /* the imported Face id by the name idx */
    int has_import[LOWER_MAX_SYMBOLS];
    int has_member[LOWER_MAX_SYMBOLS];
    int has_fnface[LOWER_MAX_SYMBOLS];
    int has_fnbind[LOWER_MAX_SYMBOLS];
    /* round 17 — the template instantiations: lower lays the
     * instantiated type (language.md — the template doors: same
     * arguments, same object). The table holds the laid Face id
     * per TEMPLATE SPELLING index (option<packet>, list<record>
     * ...); the spelling's Face carries the parameter Face id in
     * its Impl's layout.ref.face — the honest minimum: the
     * instantiated type is a Face+Impl, named by the argument
     * types, the Impl holds the parameter type reference. */
    uint16_t tmpl_spelling[LOWER_MAX_SYMBOLS]; /* the spelling index */
    uint64_t tmpl_face[LOWER_MAX_SYMBOLS];     /* the laid Face id */
    uint64_t tmpl_impl[LOWER_MAX_SYMBOLS];     /* its Impl id */
    unsigned ntmpls;
    /* round 17 — the class Faces laid so far (by the class NAME
     * spelling idx): a field/param typed to a class resolves to
     * its Face; the class builds register here as they lay */
    uint64_t class_face[LOWER_MAX_SYMBOLS];
    int has_class[LOWER_MAX_SYMBOLS];
    /* round 17 — the class field registry: every class build
     * publishes its fieldref table here (the method bodies scan
     * them by field NAME — the module's field names do not
     * repeat); the struct keeps the round 16 mc.fields route */
    fieldref_t class_fields[8][LOWER_MAX_FIELDS];
    unsigned nclass_tables;
    fieldref_t *field_tables[8];
    unsigned field_table_n[8];
    unsigned nfield_tables;
} mod_ctx_t;

/* the refuse-word auto-lay: a `refuse WORD` whose WORD the module
 * does not declare lowers the word as a NAMED VALUE OBJECT under
 * the module (language.md — the naming law: the refusal word is a
 * CamelCase named value object). The word's payload is a MARKER:
 * the high bit | (the word's name index + 1) — the high bit keeps
 * the marker from ever looking like an object ID (round 17: the
 * small markers collided with the band's real ids — the op door
 * Faces — and the print door read a refuse word as an fn
 * binding); the print door treats an unresolvable word as the
 * refusal it is. The honest value a later round replaces with a
 * registered refusal code. */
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
    uint64_t word = 0x8000000000000000ull | ((uint64_t)name_idx + 1u);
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

/* ------------------------------------------------------------------ */
/* the def build: the shared state of the stream builder               */
/* ------------------------------------------------------------------ */

/* one temp of the expression fold (a value object under the
 * def's Impl, unnamed) */
typedef struct {
    build_t *b;
    parse_t *p;
    uint16_t def;          /* the def node index */
    fieldref_t *fields;    /* the struct's fields */
    unsigned nfields;
    sym_t *syms;           /* the def's symbol table */
    unsigned nsyms;
    frame_t *frames;       /* the frame table (shared with def_lower) */
    unsigned *nframes;
    uint64_t (*import_face_of)(uint16_t name_idx, void *ctx);
    void *import_ctx;
    pymergetic_rxf_intrinsic_flow_lowered_t *out;
    uint64_t def_face_id;  /* this def's Face (the tail-call self target) */
    uint64_t def_impl_id;
    uint64_t status_id;    /* the reserved status frame object */
    mod_ctx_t *mc;         /* the module facts (enums, members, def faces) */
    stream_t *s;           /* the stream */
} dbuild_t;

/* mint one unnamed temp frame */
static uint64_t temp_mint(dbuild_t *db) {
    if (*db->nframes >= LOWER_MAX_LOCALS) {
        return 0u;
    }
    uint64_t id = 0u;
    if (id_mint(db->b, &id) != 0) {
        return 0u;
    }
    db->frames[*db->nframes].id = id;
    db->frames[*db->nframes].off = 0u;
    db->frames[*db->nframes].name = LOWER_NONE;
    db->frames[*db->nframes].type = LOWER_NONE;
    db->frames[*db->nframes].is_param = 0u;
    db->frames[*db->nframes].value2 = 0u;
    ++*db->nframes;
    return id;
}

/* resolve a base name to a value object: a frame local, a param,
 * a module const, an enum member object (Dir.upstream), or an
 * Fn<> binding — answers 0 when nothing holds the name. */
static uint64_t name_resolve(dbuild_t *db, uint16_t name_idx) {
    uint64_t obj = 0u;
    if (sym_find(db->syms, db->nsyms, name_idx, &obj) == 0) {
        return obj;
    }
    return db->import_face_of(name_idx, db->import_ctx);
}

/* find the FIELD OBJECT of a field spelling: the def's own table
 * first (the module struct — round 16), then EVERY registered
 * class's table (round 17's registry: a method reading p.src
 * finds Packet's field, self.stats finds Echo's — the scan is
 * by NAME, the names of one module do not repeat) */
static uint64_t field_of(dbuild_t *db, uint16_t attr_idx) {
    for (unsigned i = 0u; i < db->nfields; ++i) {
        if (db->fields[i].name == attr_idx) {
            return db->fields[i].field_obj;
        }
    }
    /* round 17: the class field registry */
    if (db->mc != 0) {
        for (unsigned t = 0u; t < db->mc->nfield_tables; ++t) {
            fieldref_t *tab = db->mc->field_tables[t];
            unsigned n = db->mc->field_table_n[t];
            for (unsigned i = 0u; i < n; ++i) {
                if (tab[i].name == attr_idx && tab[i].field_obj != 0u) {
                    return tab[i].field_obj;
                }
            }
        }
    }
    return 0u;
}

/* lower one PATH token to the object holding its value: a bare
 * name resolves; NAME.attr reads the field; NAME.attr.attr2
 * chains TWO field.gets (self.stats.seen — a member read through
 * a member reference). Emits the steps into the stream; answers
 * the final value object id (0: the path refuses). */
static uint64_t path_lower(dbuild_t *db, uint16_t base_idx, uint16_t attr_idx, uint16_t attr2_idx) {
    if (base_idx == LOWER_NONE) {
        return 0u;
    }
    if (attr_idx == LOWER_NONE) {
        /* a bare name — the object itself (the value rides it) */
        return name_resolve(db, base_idx);
    }
    /* THE ENUM MEMBER PATH (round 16 — language.md: enum members
     * are value objects under the enum's Face): `Dir.upstream`
     * resolves to the member's VALUE OBJECT when the base names
     * the enum the member rides (the equality `p.direction ==
     * Dir.upstream` compares the member's word) */
    if (db->mc != 0 && attr2_idx == LOWER_NONE) {
        mod_ctx_t *mc = db->mc;
        if (base_idx < LOWER_MAX_SYMBOLS && attr_idx < LOWER_MAX_SYMBOLS
            && mc->enum_faces[base_idx] != 0u && mc->has_member[attr_idx] != 0) {
            return mc->member_objs[attr_idx];
        }
    }
    /* the base: a frame object or a module const holding the
     * INSTANCE id in its payload word (the reference law) */
    uint64_t base_obj = name_resolve(db, base_idx);
    if (base_obj == 0u) {
        return 0u;
    }
    uint64_t field_obj = field_of(db, attr_idx);
    if (field_obj == 0u) {
        return 0u;
    }
    uint64_t v = temp_mint(db);
    if (v == 0u) {
        return 0u;
    }
    st_call2(db->s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET, base_obj, field_obj, v);
    if (attr2_idx == LOWER_NONE) {
        return v;
    }
    /* the second hop: v's payload names the member instance; the
     * member's field resolves the tail */
    uint64_t field2 = field_of(db, attr2_idx);
    if (field2 == 0u) {
        return 0u;
    }
    uint64_t v2 = temp_mint(db);
    if (v2 == 0u) {
        return 0u;
    }
    st_call2(db->s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET, v, field2, v2);
    return v2;
}

/* fold one node's postfix expression tokens into the stream.
 * Answers the object holding the expression's value (0: refuse).
 * The fold: a temp stack, one slot per token — PATH/NUM push,
 * OP pops two and pushes one, CALL pops its args and pushes the
 * result. The condition heads (if/elif/while) ride the node's
 * cond_op: the fold answers the two top operands and the branch
 * lays from them. */
static uint64_t expr_fold(dbuild_t *db, node_t *n) {
    if (n->expr_at == LOWER_NONE || n->expr_len == 0u) {
                return 0u; /* no expression: the caller decides */
    }
    uint64_t stack[16];
    unsigned sp = 0u;
    for (uint16_t t = 0u; t < n->expr_len; ++t) {
        etok_t *tok = &db->p->etoks[n->expr_at + t];
        if (tok->kind == ETOK_PATH) {
            uint64_t v = path_lower(db, tok->name, tok->attr, tok->attr2);
            if (v == 0u) {
                                return 0u;
            }
            if (sp >= 16u) {
                                return 0u;
            }
            stack[sp++] = v;
            continue;
        }
        if (tok->kind == ETOK_NUM) {
            /* a number literal: a translator constant object
             * under the def's Impl (lower.h — the inline word
             * lays as a value object the stream value.copies) */
            uint64_t lit = temp_mint(db);
            if (lit == 0u) {
                                return 0u;
            }
            /* the literal's word writes into the frame object's
             * payload (the frame objects lay after the stream
             * builds — the write lands through the minted id via
             * the frame table: def_lower lays the payload word
             * from the frame record) */
            {
                /* record the literal: the frame table's word slot
                 * carries it (def_lower writes value 0 for the
                 * unnamed temps; a literal temp carries its word)
                 * — reuse frames[].off as the literal word store */
                for (unsigned i = 0u; i < *db->nframes; ++i) {
                    if (db->frames[i].id == lit) {
                        db->frames[i].off = (size_t)tok->number;
                        break;
                    }
                }
            }
            if (sp >= 16u) {
                                return 0u;
            }
            stack[sp++] = lit;
            continue;
        }
        if (tok->kind == ETOK_NONE) {
            /* THE NONE VALUE (round 17): the empty Option the
             * genesis ships — a module-level value object named
             * `none` auto-laid on first use (the same law as the
             * refuse words), its word 0 (the empty Option's
             * word); the stream value.copies it like a const */
            uint64_t nv = refuse_word_lay(db->import_ctx, name_add(db->p, (const uint8_t *)"none", 4u));
            if (nv == 0u) {
                                return 0u;
            }
            if (sp >= 16u) {
                                return 0u;
            }
            stack[sp++] = nv;
            continue;
        }
        if (tok->kind == ETOK_OP) {
            if (sp < 2u) {
                                return 0u;
            }
            uint8_t slot = 0u;
            if (arith_slot_of(db->p->names[tok->name], &slot) != 0) {
                                return 0u;
            }
            uint64_t v = temp_mint(db);
            if (v == 0u) {
                                return 0u;
            }
            uint64_t a = stack[sp - 2u];
            uint64_t b2 = stack[sp - 1u];
            sp -= 2u;
            st_call3(db->s, slot, a, b2, 0u /* no discard */, v);
            stack[sp++] = v;
            continue;
        }
        if (tok->kind == ETOK_CALL) {
            /* the callee: a def Face of this module (the live
             * bind) — the args are on the stack, the result
             * object mints; a self-call (the tail recursion)
             * names this def's own Face. Round 17's two new
             * callees: `copy(x)` (the copy BUILTIN — the
             * value.copy slot, the shallow copy) and
             * `Type(args)` (the CONSTRUCTOR CALL — the callee
             * names a module type: the instance-allocation
             * shape, core.make with the type words and the field
             * defaults — the constructor is sugar for
             * make-with-defaults). */
            unsigned nargs = (unsigned)tok->number;
            if (sp < nargs || nargs > LOWER_MAX_PARAMS) {
                                return 0u;
            }
            mod_ctx_t *mc = (mod_ctx_t *)db->import_ctx;
            /* THE COPY BUILTIN: copy(x) — one argument, the
             * value.copy slot (language.md: copy(p) is shallow) */
            if (sp == 1u && tok->name < LOWER_MAX_SYMBOLS
                && c_streq(db->p->names[tok->name], (const uint8_t *)"copy", 4u) == 1
                && !(mc != 0 && tok->name < LOWER_MAX_SYMBOLS
                     && mc->has_fnface[tok->name])) {
                uint64_t res = temp_mint(db);
                if (res == 0u) {
                                        return 0u;
                }
                st_call1(db->s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY, stack[sp - 1u], res);
                sp -= 1u;
                stack[sp++] = res;
                continue;
            }
            uint64_t callee_face = 0u;
            int callee_is_type = 0;
            if (tok->name < LOWER_MAX_SYMBOLS && mc->has_fnface[tok->name]) {
                callee_face = mc->fn_face_ids[tok->name];
            } else if (db->p->nodes[db->def].name == tok->name) {
                callee_face = db->def_face_id;
            } else if (tok->name < LOWER_MAX_SYMBOLS && mc != 0
                       && mc->has_import[tok->name]) {
                /* ROUND LX — THE IMPORTED CALLEE: the name names a
                 * Face the module IMPORTS (the lay doors' own
                 * Faces — mint_pool, band_write): the CALL step's
                 * target is the door's Face id on the band, the
                 * live bind / the LX stand-in resolve it at run
                 * time. No stub def, no re-point. */
                callee_face = mc->import_face[tok->name];
            } else if (tok->name < LOWER_MAX_SYMBOLS && mc != 0
                       && (mc->has_class[tok->name]
                           || (mc->struct_impl != 0u && mc->struct_face != 0u))) {
                /* the CONSTRUCTOR CALL: the callee names a type
                 * of this module — resolve the type's Face by
                 * the LOWERCASE NAME (the module-bag walk — the
                 * naming law), never the stale struct pointer
                 * (the class build moves mc.struct_face) */
                uint64_t tf = 0u;
                {
                    char lname[LOWER_MAX_NAME];
                    camel_lower(db->p->names[tok->name], lname, sizeof(lname));
                    uint64_t cur = db->b->mod_bag.head;
                    for (uint64_t c = 0u;
                         c < db->b->mod_bag.count && cur != 0u && tf == 0u; ++c) {
                        size_t coff = 0u;
                        if (pymergetic_rxf_intrinsic_index_lookup(
                                db->b->band, db->b->band_len, cur, &coff
                            )
                            != 0) {
                            break;
                        }
                        pymergetic_rxf_intrinsic_core_layout_t lay;
                        if (pymergetic_rxf_intrinsic_core_layout_read(
                                pymergetic_rxf_intrinsic_core_ptr_add(db->b->band, coff),
                                &lay
                            )
                            != 0) {
                            break;
                        }
                        if (lay.name_bytes == c_strlen(lname)) {
                            uint8_t nbuf[256];
                            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                                pymergetic_rxf_intrinsic_core_ptr_add(db->b->band, coff),
                                pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
                            );
                            if (got > 0 && c_streq(lname, nbuf, (size_t)got) == 1) {
                                tf = cur; /* the Face child itself */
                            }
                        }
                        if (pymergetic_rxf_intrinsic_core_word_get(
                                pymergetic_rxf_intrinsic_core_ptr_add(db->b->band, coff), 3u,
                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                            )
                            != 0) {
                            break;
                        }
                    }
                }
                if (tf != 0u) {
                    callee_face = tf;
                    callee_is_type = 1;
                }
            }
            if (callee_is_type != 0 && callee_face != 0u) {
                /* THE INSTANCE-ALLOCATION (round 17 — the
                 * constructor-as-make law): a translator
                 * INSTANCE object under the def's Impl — a
                 * value object whose payload IS the instance's
                 * field words (the TYPE'S DEFAULTS — the class
                 * frame's `default.<field>` words at the field
                 * offsets; a struct carries zeros), the
                 * type.face prefix names the constructed
                 * type's Face. The CONSTRUCTOR ARGUMENTS are
                 * run-time values: the fold lays field.set
                 * steps AFTER the instance — the args write
                 * the instance's fields in declaration order
                 * at RUN time (the argv objects ride the
                 * steps; the instance object's id word is the
                 * value the DECL copies). */
                uint64_t inst = temp_mint(db);
                if (inst == 0u) {
                                        return 0u;
                }
                /* THE HOLDER: the reference law — a variable
                 * holds the INSTANCE'S ID. The instance object
                 * (laid at the frame lay with the type defaults)
                 * never rides the stream itself; the stream
                 * speaks a LITERAL temp whose word IS the
                 * instance's id — the field.set steps resolve
                 * their base through it (base word → the id →
                 * the instance payload), and the DECL's value.copy
                 * lands the id in the local (the instance IS
                 * the value) */
                uint64_t holder = temp_mint(db);
                if (holder == 0u) {
                                        return 0u;
                }
                for (unsigned i = 0u; i < *db->nframes; ++i) {
                    if (db->frames[i].id == holder) {
                        db->frames[i].off = (size_t)inst; /* the literal word: the id */
                        break;
                    }
                }
                /* record the instance: the frame table carries
                 * the type spelling (the frame lay builds the
                 * default payload from it) */
                for (unsigned i = 0u; i < *db->nframes; ++i) {
                    if (db->frames[i].id == inst) {
                        db->frames[i].type = (uint16_t)tok->name;
                        db->frames[i].is_param = 2u; /* the instance mark */
                        break;
                    }
                }
                /* the field.set steps: the args write the
                 * instance's fields — the field objects come
                 * from the CONSTRUCTED TYPE'S Impl (the field
                 * pairs: the type's own declaration order), the
                 * args in order; the unfilled fields keep the
                 * defaults */
                {
                    uint64_t ifields[LOWER_MAX_PARAMS];
                    unsigned nifields = 0;
                    /* the type's Impl: the Face's current */
                    size_t cf_off = 0u;
                    if (pymergetic_rxf_intrinsic_index_lookup(
                            db->b->band, db->b->band_len, callee_face, &cf_off
                        )
                        == 0) {
                        pymergetic_rxf_intrinsic_core_layout_t cflay;
                        if (pymergetic_rxf_intrinsic_core_layout_read(
                                pymergetic_rxf_intrinsic_core_ptr_add(db->b->band, cf_off),
                                &cflay
                            )
                            == 0) {
                            size_t place = 0u;
                            if (pymergetic_rxf_intrinsic_core_word_place(
                                    &cflay, 4u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                    &place
                                )
                                == 0) {
                                uint64_t cimpl = pymergetic_rxf_intrinsic_core_word_read(
                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                        db->b->band, cf_off + place
                                    ),
                                    8u
                                );
                                size_t ci_off = 0u;
                                if (pymergetic_rxf_intrinsic_index_lookup(
                                        db->b->band, db->b->band_len, cimpl, &ci_off
                                    )
                                    == 0) {
                                    pymergetic_rxf_intrinsic_core_layout_t cilay;
                                    if (pymergetic_rxf_intrinsic_core_layout_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                db->b->band, ci_off
                                            ),
                                            &cilay
                                        )
                                        == 0) {
                                        uint64_t ifn = 0u;
                                        uint8_t ic5 =
                                            pymergetic_rxf_intrinsic_core_caps_get(
                                                &cilay.header, 5u
                                            );
                                        if ((ic5
                                             & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT)
                                                != 0u
                                            && pymergetic_rxf_intrinsic_core_word_place(
                                                   &cilay, 5u,
                                                   PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT,
                                                   &place
                                               )
                                                == 0) {
                                            ifn = pymergetic_rxf_intrinsic_core_word_read(
                                                pymergetic_rxf_intrinsic_core_ptr_add(
                                                    db->b->band, ci_off + place
                                                ),
                                                8u
                                            );
                                        }
                                        /* the pairs behind the words */
                                        size_t pairs_at = ci_off + cilay.words_start
                                                        + cilay.words_len;
                                        {
                                            uint8_t c3b =
                                                pymergetic_rxf_intrinsic_core_caps_get(
                                                    &cilay.header, 3u
                                                );
                                            if ((c3b
                                                 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT)
                                                    != 0u
                                                && pymergetic_rxf_intrinsic_core_word_place(
                                                       &cilay, 3u,
                                                       PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT,
                                                       &place
                                                   )
                                                    == 0) {
                                                uint64_t bn =
                                                    pymergetic_rxf_intrinsic_core_word_read(
                                                        pymergetic_rxf_intrinsic_core_ptr_add(
                                                            db->b->band, ci_off + place
                                                        ),
                                                        8u
                                                    );
                                                pairs_at += 16u * (size_t)bn;
                                            }
                                        }
                                        for (uint64_t f2 = 0u;
                                             f2 < ifn && nifields < nargs; ++f2) {
                                            ifields[nifields] =
                                                pymergetic_rxf_intrinsic_core_word_read(
                                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                                        db->b->band,
                                                        pairs_at + 16u * (size_t)f2
                                                    ),
                                                    8u
                                                );
                                            ++nifields;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (nifields < nargs) {
                                                return 0u; /* more args than fields: refuse */
                    }
                    for (unsigned i = 0u; i < nargs; ++i) {
                        st_call3(
                            db->s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET, holder,
                            ifields[i], stack[sp - nargs + i], 0u /* the discard */
                        );
                    }
                }
                (void)callee_face;
                sp -= nargs;
                stack[sp++] = holder;
                continue;
            }
            if (callee_face == 0u) {
                                return 0u;
            }
            uint64_t res = temp_mint(db);
            if (res == 0u) {
                                return 0u;
            }
            st_calln(db->s, callee_face, &stack[sp - nargs], nargs, res);
            sp -= nargs;
            stack[sp++] = res;
            continue;
        }
        if (tok->kind == ETOK_MCALL) {
            /* round 17 — THE METHOD CALL: base.method(args) —
             * the method's Face resolves through the module's
             * fn table (the method laid as a def Face under the
             * class's Impl; the fn table registers it by name),
             * the argv carries the BASE object first (self
             * rides the argv bind), the args follow. The
             * parentheses' args are on the stack. */
            unsigned nargs = (unsigned)tok->number;
            if (sp < nargs || nargs + 1u > LOWER_MAX_PARAMS + 1u) {
                                return 0u;
            }
            mod_ctx_t *mc = (mod_ctx_t *)db->import_ctx;
            uint64_t method_face = 0u;
            if (tok->name < LOWER_MAX_SYMBOLS && mc != 0 && mc->has_fnface[tok->name]) {
                method_face = mc->fn_face_ids[tok->name];
            }
            if (method_face == 0u) {
                                return 0u;
            }
            uint64_t base_obj = name_resolve(db, tok->attr);
            if (base_obj == 0u) {
                                return 0u;
            }
            uint64_t res = temp_mint(db);
            if (res == 0u) {
                                return 0u;
            }
            /* the argv: base + the args (they sit on the stack) */
            {
                uint64_t argv[LOWER_MAX_PARAMS + 1u];
                argv[0] = base_obj;
                for (unsigned i = 0u; i < nargs; ++i) {
                    argv[i + 1u] = stack[sp - nargs + i];
                }
                st_calln(db->s, method_face, argv, nargs + 1u, res);
            }
            sp -= nargs;
            stack[sp++] = res;
            continue;
        }
                return 0u;
    }
    if (sp != 1u) {
                return 0u;
    }
    return stack[0];
}

/* THE COPY PROPAGATION (the honest tail of the fold): when the
 * fold's value is the RESULT of the stream's LAST step, the
 * effect copy folds away — the last step's result word re-points
 * at the destination and the copy never lays. `u32 tmp =
 * self.src` lowers to field.get(self, src) -> tmp, the subset's
 * own shape (no temp, no copy); the arithmetic folds keep their
 * final copy (the last step's result feeds nothing else).
 *
 * ROUND 17 — THE CTOR HOLDER LAW: a value.copy OFF a constructor
 * holder never sinks — the holder temp's word names the INSTANCE
 * object (a typed value, not a step result): sinking would fold
 * the DECL's assignment into the caller (the `Packet p =
 * Packet(...)` shape loses p), the print could not reconstruct
 * the call. The sink keeps the copy. */
static int fold_sink(stream_t *s, uint64_t v, uint64_t dest) {
    if (v == dest) {
        return 0; /* already there */
    }
    if (s->n < 6u || s->has_call == 0 || s->last_call_at >= s->n) {
        return -1;
    }
    /* the last step: a CALL whose result word is v? */
    size_t last_at = s->last_call_at;
    if (s->words[last_at] != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
        return -1;
    }
    if (s->n < last_at + 4u) {
        return -1; /* the step is malformed */
    }
    if (s->words[s->n - 1u] != v) {
        return -1; /* the last step does not feed v */
    }
    /* the ctor holder law: a VALUE_COPY of a holder never sinks */
    if (s->words[last_at + 1u] == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY) {
        return -1;
    }
    s->words[s->n - 1u] = dest; /* re-point the result */
    return 0;
}

/* the condition's compare: fold the node's tokens; the sides sit
 * on the fold's stack (left, right); the compare op rides the
 * node's cond_op. Answers the condition object (0: refuse). */
static uint64_t cond_lower(dbuild_t *db, node_t *n) {
    if (n->expr_at == LOWER_NONE || n->expr_len == 0u) {
                return 0u;
    }
    /* the fold: walk the tokens keeping the LAST TWO pushed values
     * (the condition's sides); a single-path condition (no compare
     * op) answers the path's object — the branch reads its word */
    uint64_t stack[16];
    unsigned sp = 0u;
    for (uint16_t t = 0u; t < n->expr_len; ++t) {
        etok_t *tok = &db->p->etoks[n->expr_at + t];
        if (tok->kind == ETOK_PATH) {
            uint64_t v = path_lower(db, tok->name, tok->attr, tok->attr2);
            if (v == 0u) {
                                return 0u;
            }
            if (sp >= 16u) {
                                return 0u;
            }
            stack[sp++] = v;
            continue;
        }
        if (tok->kind == ETOK_NUM) {
            uint64_t lit = temp_mint(db);
            if (lit == 0u) {
                                return 0u;
            }
            for (unsigned i = 0u; i < *db->nframes; ++i) {
                if (db->frames[i].id == lit) {
                    db->frames[i].off = (size_t)tok->number;
                    break;
                }
            }
            if (sp >= 16u) {
                                return 0u;
            }
            stack[sp++] = lit;
            continue;
        }
        if (tok->kind == ETOK_NONE) {
            /* the none value (round 17): the auto-laid module
             * object, the same law as the expr fold's */
            uint64_t nv = refuse_word_lay(db->import_ctx, name_add(db->p, (const uint8_t *)"none", 4u));
            if (nv == 0u) {
                                return 0u;
            }
            if (sp >= 16u) {
                                return 0u;
            }
            stack[sp++] = nv;
            continue;
        }
        if (tok->kind == ETOK_OP) {
            if (sp < 2u) {
                return 0u;
            }
            uint8_t slot = 0u;
            if (arith_slot_of(db->p->names[tok->name], &slot) != 0) {
                return 0u;
            }
            uint64_t v = temp_mint(db);
            if (v == 0u) {
                return 0u;
            }
            uint64_t a = stack[sp - 2u];
            uint64_t b2 = stack[sp - 1u];
            sp -= 2u;
            st_call3(db->s, slot, a, b2, 0u, v);
            stack[sp++] = v;
            continue;
        }
        return 0u;
    }
    if (sp == 1u && n->cond_op == 0u) {
        /* a bare condition: the branch reads the object's word */
        return stack[0];
    }
    if (sp != 2u || n->cond_op == 0u) {
        return 0u;
    }
    uint64_t cond = temp_mint(db);
    if (cond == 0u) {
        return 0u;
    }
    st_call3(db->s, (uint64_t)n->cond_op, stack[0], stack[1], 0u, cond);
    return cond;
}

/* emit one block's statements (the recursive half). `from`/`to`
 * name the node range; `parent` the owning def. Answers the
 * refuse word or 0. */
static uint64_t block_emit(dbuild_t *db, uint16_t from, uint16_t to, uint16_t parent) {
    parse_t *p = db->p;
    stream_t *s = db->s;
    uint64_t status_id = db->status_id; /* the reserved status frame */

    uint16_t j = from;
    while (j != LOWER_NONE && j < to && j < p->nnodes) {
        node_t *m = &p->nodes[j];
        if (m->parent != parent) {
            ++j;
            continue;
        }
        switch (m->kind) {
        case NODE_DECL: {
            /* a local: TYPE NAME = EXPR — the frame object mints,
             * the RHS folds into it */
            if (*db->nframes >= LOWER_MAX_LOCALS) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            uint64_t lid = 0u;
            if (id_mint(db->b, &lid) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
            }
            db->frames[*db->nframes].id = lid;
            db->frames[*db->nframes].off = 0u;
            db->frames[*db->nframes].name = m->name;
            db->frames[*db->nframes].type = m->type;
            db->frames[*db->nframes].is_param = 0u;
            db->frames[*db->nframes].value2 = 0u;
            ++*db->nframes;
            if (sym_add(db->syms, &db->nsyms, m->name, lid) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
            }
            uint64_t v = expr_fold(db, m);
            if (v == 0u) {
    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
            }
            /* the local takes the value: the fold's last step
             * re-points at the local when it feeds it (the copy
             * propagation), else a value.copy */
            if (v != lid) {
                if (fold_sink(s, v, lid) != 0) {
                    st_call1(s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY, v, lid);
                }
            }
            break;
        }
        case NODE_ASSIGN: {
            /* TARGET = EXPR — a field target field.sets; a bare
             * local value.copies; the double path chains */
            uint64_t v = expr_fold(db, m);
            if (v == 0u) {
    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
            }
            if (m->attr == LOWER_NONE) {
                /* a bare local target */
                uint64_t tgt = 0u;
                if (sym_find(db->syms, db->nsyms, m->base, &tgt) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                }
                if (v != tgt) {
                    if (fold_sink(s, v, tgt) != 0) {
                        st_call1(s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY, v, tgt);
                    }
                }
                break;
            }
            if (m->attr2 == LOWER_NONE) {
                /* TARGET.ATTR = EXPR */
                uint64_t base_obj = name_resolve(db, m->base);
                if (base_obj == 0u) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                }
                uint64_t field_obj = field_of(db, m->attr);
                if (field_obj == 0u) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                }
                st_call3(
                    s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET, base_obj, field_obj,
                    v, status_id
                );
                break;
            }
            /* TARGET.ATTR.ATTR2 = EXPR — the double member path:
             * read the head (TARGET.ATTR) into a temp, set the
             * tail through it */
            uint64_t head = path_lower(db, m->base, m->attr, LOWER_NONE);
            if (head == 0u) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            uint64_t field2 = field_of(db, m->attr2);
            if (field2 == 0u) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            st_call3(
                s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET, head, field2, v, status_id
            );
            break;
        }
        case NODE_IF:
        case NODE_ELIF: {
            /* THE BRANCH CHAIN (language.md — the lowering table:
             * if/elif/else lowers to nested BRANCH steps with
             * then/else indices). THE HONEST ALGORITHM: this arm
             * folds its condition and lays its branch; the then
             * block emits; the chain's remaining arms (the
             * sibling elif/else nodes that follow) emit as the
             * CURRENT branch's else path, each arm's branch
             * chaining the same way — the else of every branch
             * points at the NEXT arm's condition steps, the last
             * arm's else points at the code after the chain.
             * print reconstructs the chain from exactly these
             * indices (print.c — the branch-chain walk). */
            size_t branch_at = 0u; /* the arm whose else patches next */
            size_t arm_jump_at[24]; /* round 18: each arm's break jump */
            unsigned arm_jumps = 0u;
            uint16_t arm = j;      /* the chain node emitting now */
            for (;;) {
                node_t *am = &p->nodes[arm];
                /* the arm's condition start — captured BEFORE the
                 * cond steps emit: the previous arm's else points
                 * HERE (the chain's next condition, the runner
                 * falls into it, the printer reconstructs the
                 * elif head from the same index — round 18 keeps
                 * the round-16 contract: the else names the next
                 * arm's CONDITION, never its branch step) */
                size_t arm_cond_at = s->n;
                uint64_t cond = cond_lower(db, am);
                if (cond == 0u) {
    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
                }
                size_t this_branch = s->n;
                if (branch_at != 0u) {
                    /* the previous arm's else points HERE */
                    s->words[branch_at + 3u] = (uint64_t)arm_cond_at;
                }
                st_branch(s, cond, 0u, 0u); /* then patched below */
                /* the then block: the body right after the branch */
                s->words[this_branch + 2u] = (uint64_t)s->n;
                uint64_t r = block_emit(db, am->body_start, am->body_end, parent);
                if (r != 0u) {
                    return r;
                }
                /* ROUND 18 — THE ARM'S BREAK: a matched arm's body
                 * must NOT fall into the next arm's condition. The
                 * tour's chains ended every arm with a return (the
                 * fall-through never showed); the composed
                 * translator's arms are plain assigns — the pc ran
                 * ARM AFTER ARM when the first matched. The jump's
                 * target: the chain's end, patched when the chain
                 * closes (the last arm's jump lands after the
                 * final arm — the code that follows the chain). */
                int arm_ends_return = 0;
                for (uint16_t bn = am->body_start;
                     bn != LOWER_NONE && bn < am->body_end && bn < p->nnodes; ++bn) {
                    if (p->nodes[bn].parent == arm && p->nodes[bn].kind == NODE_RETURN) {
                        arm_ends_return = 1;
                        break;
                    }
                }
                if ((p->nodes[arm].kind == NODE_IF || p->nodes[arm].kind == NODE_ELIF)
                    && arm_ends_return == 0) {
                    st_jump(s, 0u); /* the target patched below */
                    arm_jump_at[arm_jumps] = s->n - 2u;
                    ++arm_jumps;
                }
                branch_at = this_branch;
                /* the next arm: the sibling elif/else after this
                 * one. ROUND 18 — THE BODY SKIP: the scan walks
                 * past THIS arm's own body range (its statements
                 * are the arm's, not chain enders) and pairs the
                 * next elif/else SIBLING; a statement outside the
                 * arm's body still ends the chain. The round-16
                 * reader broke at the arm's first body node — an
                 * else could never pair (elif paired only because
                 * its own chain case ran as a fresh walk); the
                 * selfhost's else arms lower now. */
                uint16_t next_arm = LOWER_NONE;
                {
                    uint16_t body_end = am->body_end;
                    for (uint16_t k = (uint16_t)(arm + 1u); k < p->nnodes; ++k) {
                        node_t *cand = &p->nodes[k];
                        if (cand->parent != parent) {
                            continue;
                        }
                        /* ROUND 20 — THE CONTAINMENT LAW: the body check
                         * comes FIRST. An elif/else inside THIS arm's body
                         * belongs to a NESTED chain (round 19 paired it
                         * here — the nested else's block emitted twice,
                         * once per chain, and the outer's arm breaks
                         * patched past the duplication: the scrambled
                         * streams the composed translator's statement
                         * walkers carried). A sibling elif/else sits at
                         * k == body_end (the walk broke there), so the
                         * reorder keeps the legitimate pairing. */
                        if (body_end != LOWER_NONE && k < body_end) {
                            continue; /* inside THIS arm's body */
                        }
                        if (cand->kind == NODE_ELIF || cand->kind == NODE_ELSE) {
                            next_arm = k;
                            break;
                        }
                        break; /* any other statement ends the chain */
                    }
                }
                if (next_arm == LOWER_NONE) {
                    break;
                }
                if (p->nodes[next_arm].kind == NODE_ELSE) {
                    /* the final arm: its block IS the else path */
                    size_t else_at = s->n;
                    uint64_t r2 = block_emit(
                        db, p->nodes[next_arm].body_start, p->nodes[next_arm].body_end, parent
                    );
                    if (r2 != 0u) {
                        return r2;
                    }
                    s->words[branch_at + 3u] = (uint64_t)else_at;
                    branch_at = 0u; /* the chain closed */
                    j = next_arm;   /* the outer walk resumes past it */
                    break;
                }
                arm = next_arm; /* an elif: the loop continues the chain */
                j = next_arm;
            }
            if (branch_at != 0u) {
                /* the chain ended without an else: the last
                 * branch's else is the code after the chain */
                s->words[branch_at + 3u] = (uint64_t)s->n;
            }
            /* round 18 — THE ARMS' BREAKS: every matched arm's
             * jump lands at the chain's end (the code after) */
            for (unsigned ji = 0u; ji < arm_jumps; ++ji) {
                s->words[arm_jump_at[ji] + 1u] = (uint64_t)s->n;
            }
            /* the walk resumes past the consumed THEN block: the
             * last statement node of the arm's body range (the
             * inner block_emit walked those nodes already) */
            {
                node_t *am2 = &p->nodes[j];
                uint16_t skip_to = am2->body_end;
                if (skip_to != LOWER_NONE && skip_to > j) {
                    j = (uint16_t)(skip_to - 1u); /* ++j at the loop's tail */
                }
            }
            break;
        }
        case NODE_ELSE: {
            /* a stray else without a chain head: the parse pairs
             * them; reaching one here is a chain bug — refuse */
    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
        }
        case NODE_WHILE: {
            /* THE LOOP (flow.md: the exit IS a branch back): the
             * condition's steps sit at the top (the C compiler's
             * `top:` label); the branch then = the body, else =
             * the exit; the body ends with a JUMP back to the
             * top — the branch-back index. No new step kind:
             * BRANCH (the exit) + JUMP (the back edge) ARE the
             * loop. */
            size_t top = s->n;
            uint64_t cond = cond_lower(db, m);
            if (cond == 0u) {
    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
            }
            size_t branch_at = s->n;
            st_branch(s, cond, 0u, 0u);
            uint64_t r = block_emit(db, m->body_start, m->body_end, parent);
            if (r != 0u) {
                return r;
            }
            /* the back edge: jump to the condition's top */
            st_jump(s, (uint64_t)top);
            /* the branch: then = the body (right after the branch),
             * else = here (the exit) */
            s->words[branch_at + 2u] = (uint64_t)(branch_at + 4u);
            s->words[branch_at + 3u] = (uint64_t)s->n;
            /* the walk resumes past the consumed body */
            {
                uint16_t skip_to = m->body_end;
                if (skip_to != LOWER_NONE && skip_to > j) {
                    j = (uint16_t)(skip_to - 1u);
                }
            }
            break;
        }
        case NODE_REFUSE: {
            /* refuse WORD: a value.copy of the word's object into
             * the status, then RETURN — the run ends refused. An
             * undeclared word AUTO-LAYS (the naming law). */
            uint64_t word_obj = db->import_face_of(m->name, db->import_ctx);
            if (word_obj == 0u) {
                word_obj = refuse_word_lay(db->import_ctx, m->name);
            }
            if (word_obj == 0u) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
            }
            st_call1(s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY, word_obj, status_id);
            st_return(s);
            break;
        }
        case NODE_EXPRSTMT: {
            /* round 17 — the expression statement: a bare call
             * (f(q), self.swap(p)) — the fold lays the call, the
             * answer drops (a temp result object mints; nothing
             * reads it — the honest shape: the stream keeps the
             * step, the run stores into the temp) */
            {
                uint64_t v = expr_fold(db, m);
                if (v == 0u) {
    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
                }
                (void)v; /* the answer drops */
            }
            break;
        }
        case NODE_RETURN: {
            /* return [EXPR]: the fold answers the value object; a
             * call rides the live bind; the word lands in the
             * status, the RETURN answers it */
            if (m->expr_len != 0u) {
                uint64_t v = expr_fold(db, m);
                if (v == 0u) {
    return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT;
                }
                if (v != status_id) {
                    if (fold_sink(s, v, status_id) != 0) {
                        st_call1(
                            s, PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY, v, status_id
                        );
                    }
                }
            }
            st_return(s);
            break;
        }
        default:
            break;
        }
        if (!s->ok) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
        }
        ++j;
    }
    return 0u;
}


/* THE TYPE RESOLVER (round 17): a TYPE spelling of the text — a
 * scalar (u32, through the module's imports), a struct/class of
 * this module (the laid Face child of the lowercase name), or a
 * TEMPLATE instantiation `Template<Arg>` — answers the type's
 * Face id (0: unresolved). The template spelling lowers through
 * the instantiation law (language.md — the template doors): the
 * first use lays the instantiated type — a Face named by the
 * argument types (option<packet>) whose Impl carries the
 * parameter type's Face id in layout.ref.face — the second use
 * finds the SAME object (same arguments, same object; the
 * spelling table pins it). */
static int tmpl_spelling_add(mod_ctx_t *m, uint16_t spelling, unsigned *out_at) {
    for (unsigned i = 0u; i < m->ntmpls; ++i) {
        if (m->tmpl_spelling[i] == spelling) {
            *out_at = i;
            return 1; /* already laid */
        }
    }
    if (m->ntmpls >= LOWER_MAX_SYMBOLS) {
        return -1;
    }
    m->tmpl_spelling[m->ntmpls] = spelling;
    *out_at = m->ntmpls;
    ++m->ntmpls;
    return 0;
}

/* split a template spelling `template<arg>` — answers the two
 * name indexes; -1 when the spelling carries no <> */
static int tmpl_split(parse_t *p, uint16_t spelling, uint16_t *out_tname, uint16_t *out_arg) {
    const char *s = p->names[spelling];
    size_t at = 0u;
    while (s[at] != '\0' && s[at] != '<') {
        ++at;
    }
    if (s[at] != '<') {
        return -1;
    }
    uint16_t tn = name_add(p, (const uint8_t *)s, at);
    if (tn == LOWER_NONE) {
        return -1;
    }
    size_t arg_start = at + 1u;
    size_t arg_len = 0u;
    while (s[arg_start + arg_len] != '\0' && s[arg_start + arg_len] != '>') {
        ++arg_len;
    }
    if (arg_len == 0u || s[arg_start + arg_len] != '>') {
        return -1;
    }
    uint16_t arg = name_add(p, (const uint8_t *)s + arg_start, arg_len);
    if (arg == LOWER_NONE) {
        return -1;
    }
    *out_tname = tn;
    *out_arg = arg;
    return 0;
}

/* ROUND IN — the transaction's undo: walk the base Impls
 * before the failing one and decrement what the pass incremented
 * (the transaction law: no half inheritance). A base that no
 * longer resolves or lost its word skips (the best-effort undo —
 * the refuse still names the failure, the band keeps the counts
 * it can lawfully roll back). */
static void inherit_undo(uint8_t *band, size_t band_len, const uint64_t *impls, unsigned upto) {
    for (unsigned bj = 0u; bj < upto; ++bj) {
        size_t uoff = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impls[bj], &uoff) != 0) {
            continue;
        }
        uint64_t rv = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, uoff), 3u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, &rv
            )
            == 0 && rv != 0u) {
            (void)pymergetic_rxf_intrinsic_core_word_set(
                band + uoff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, rv - 1u
            );
        }
    }
}

/* resolve one TYPE spelling to a Face id. The spelling index may
 * name a scalar import, a struct/class of this module, or a
 * template instantiation (laying it on first use). Answers 0
 * when nothing resolves. */
static uint64_t type_face_resolve(
    build_t *b, parse_t *p, mod_ctx_t *mc, uint16_t spelling, pymergetic_rxf_intrinsic_flow_lowered_t *out
) {
    const char *tnm = p->names[spelling];
    /* a scalar: the module's import child of that name carries
     * the Face id in its type.face prefix field */
    {
        uint64_t cur = b->mod_bag.head;
        for (uint64_t c = 0u; c < b->mod_bag.count && cur != 0u; ++c) {
            size_t coff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(b->band, b->band_len, cur, &coff) != 0) {
                return 0u;
            }
            pymergetic_rxf_intrinsic_core_layout_t lay;
            if (pymergetic_rxf_intrinsic_core_layout_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff), &lay
                )
                != 0) {
                return 0u;
            }
            if (lay.name_bytes == c_strlen(tnm)) {
                uint8_t nbuf[256];
                int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                    pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff),
                    pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
                );
                if (got > 0 && c_streq(tnm, nbuf, (size_t)got) == 1) {
                    uint64_t fid = 0u;
                    if (type_face_of(b->band, coff, &fid) == 0) {
                        return fid;
                    }
                }
            }
            if (pymergetic_rxf_intrinsic_core_word_get(
                    pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff), 3u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                )
                != 0) {
                return 0u;
            }
        }
    }
    /* a struct/class of this module: the lowercase Face child */
    {
        /* the CLASS TABLE first (round 17): a class build
         * registered its Face by the CamelCase spelling — a
         * nested class's Face hangs under the OUTER class's
         * Impl (the tree law), never the module's bag; the
         * table is the honest route */
        if (mc != 0 && spelling < LOWER_MAX_SYMBOLS && mc->has_class[spelling]) {
            return mc->class_face[spelling];
        }
        char lname[LOWER_MAX_NAME];
        camel_lower(tnm, lname, sizeof(lname));
        uint64_t cur = b->mod_bag.head;
        for (uint64_t c = 0u; c < b->mod_bag.count && cur != 0u; ++c) {
            size_t coff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(b->band, b->band_len, cur, &coff) != 0) {
                return 0u;
            }
            pymergetic_rxf_intrinsic_core_layout_t lay;
            if (pymergetic_rxf_intrinsic_core_layout_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff), &lay
                )
                != 0) {
                return 0u;
            }
            if (lay.name_bytes == c_strlen(lname)) {
                uint8_t nbuf[256];
                int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                    pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff),
                    pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
                );
                if (got > 0 && c_streq(lname, nbuf, (size_t)got) == 1) {
                    return cur; /* the Face child itself */
                }
            }
            if (pymergetic_rxf_intrinsic_core_word_get(
                    pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff), 3u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                )
                != 0) {
                return 0u;
            }
        }
    }
    /* a TEMPLATE instantiation: Template<Arg> — the spelling
     * names the door (option/list); the argument resolves first
     * (a scalar, a struct/class); the FIRST use lays the
     * instantiated Face (named template<arg> in lowercase), the
     * second finds it (same arguments, same object) */
    {
        uint16_t tname = LOWER_NONE;
        uint16_t targ = LOWER_NONE;
        if (tmpl_split(p, spelling, &tname, &targ) != 0) {
            return 0u; /* not a template spelling: unresolved */
        }
        /* the argument's Face: scalars and module types */
        uint64_t arg_face = type_face_resolve(b, p, mc, targ, out);
        if (arg_face == 0u) {
            return 0u;
        }
        /* the spelling table: the same arguments find the same
         * object */
        unsigned at = 0u;
        int laid = tmpl_spelling_add(mc, spelling, &at);
        if (laid < 0) {
            return 0u; /* the table is full */
        }
        if (laid == 1) {
            return mc->tmpl_face[at];
        }
        /* lay the instantiated type: Face (template<arg>, the
         * lowercase spelling of the whole instantiation) + Impl
         * carrying layout.ref.face = the argument's Face (the
         * parameter reference — the honest minimum the docs
         * name) */
        uint64_t face_id = 0u;
        uint64_t impl_id = 0u;
        if (id_mint(b, &face_id) != 0 || id_mint(b, &impl_id) != 0) {
            return 0u;
        }
        char lname[LOWER_MAX_NAME];
        camel_lower(p->names[spelling], lname, sizeof(lname));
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
                    b, b->module_off, b->module_id, &b->mod_bag, face_id, lname, 0u, 0, 0u,
                    extra, 3u, &fid, &foff
                )
                != 0) {
                return 0u;
            }
        }
        {
            pymergetic_rxf_intrinsic_core_make_t spec;
            len_empty(&spec.len);
            unsigned w = 0u;
            spec.words[w].caps_k = 2u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[w].value = impl_id;
            ++w;
            /* ROUND CH — the circle words (threaded by obj_lay's pass) */
            spec.words[w].caps_k = 2u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
            spec.words[w].value = 0u;
            ++w;
            spec.words[w].caps_k = 2u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
            spec.words[w].value = 0u;
            ++w;
            spec.words[w].caps_k = 3u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
            spec.words[w].value = face_id;
            ++w;
            spec.words[w].caps_k = 3u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
            spec.words[w].value = 0u;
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
            /* the parameter reference: layout.ref.face names the
             * argument's Face (the instantiated type holds the
             * parameter list — one parameter this round) */
            spec.words[w].caps_k = 5u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE;
            spec.words[w].value = arg_face;
            ++w;
            spec.nwords = w;
            spec.pairs = 0;
            spec.pairs_bytes = 0u;
            size_t ioff = 0u;
            if (obj_lay(b, &spec, &ioff) != 0) {
                return 0u;
            }
        }
        mc->tmpl_face[at] = face_id;
        mc->tmpl_impl[at] = impl_id;
        if (out != 0) {
            out->nobjects += 0u; /* obj_lay counted the pair */
        }
        return face_id;
    }
}

static uint64_t def_lower(
    build_t *b, parse_t *p, uint16_t def, uint64_t module_face_hint, fieldref_t *fields,
    unsigned nfields, uint64_t import_face_of(uint16_t name_idx, void *ctx), void *import_ctx,
    pymergetic_rxf_intrinsic_flow_lowered_t *out, uint64_t *out_face_id
);
/* round 17 — the method/owner context: a def whose parent is a
 * class lays its Face under the CLASS'S Impl (the tree law), a
 * nested def under its OUTER def's Impl; face_bag 0 names the
 * module (the round 16 shape). */
static uint64_t def_lower_owned(
    build_t *b, parse_t *p, uint16_t def, fieldref_t *fields, unsigned nfields,
    uint64_t import_face_of(uint16_t name_idx, void *ctx), void *import_ctx,
    pymergetic_rxf_intrinsic_flow_lowered_t *out, uint64_t *out_face_id,
    size_t face_parent_off, uint64_t face_parent_id, bag_t *face_bag
);

static uint64_t def_lower(
    build_t *b, parse_t *p, uint16_t def, uint64_t module_face_hint, fieldref_t *fields,
    unsigned nfields, uint64_t import_face_of(uint16_t name_idx, void *ctx), void *import_ctx,
    pymergetic_rxf_intrinsic_flow_lowered_t *out, uint64_t *out_face_id
) {
    (void)module_face_hint;
    return def_lower_owned(
        b, p, def, fields, nfields, import_face_of, import_ctx, out, out_face_id, 0u, 0u, 0
    );
}

static uint64_t def_lower_owned(
    build_t *b, parse_t *p, uint16_t def, fieldref_t *fields, unsigned nfields,
    uint64_t import_face_of(uint16_t name_idx, void *ctx), void *import_ctx,
    pymergetic_rxf_intrinsic_flow_lowered_t *out, uint64_t *out_face_id,
    size_t face_parent_off, uint64_t face_parent_id, bag_t *face_bag
) {
    node_t *d = &p->nodes[def];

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
    stream_t s = {{0u}, 0u, 1, 0u, 0u, 0};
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
    frames[nframes].type = LOWER_NONE;
    frames[nframes].is_param = 0u;
    frames[nframes].value2 = 0u;
    ++nframes;
    frames[nframes].id = status_id;
    frames[nframes].off = 0u;
    frames[nframes].name = name_add(p, (const uint8_t *)"status", 6u);
    frames[nframes].type = LOWER_NONE;
    frames[nframes].is_param = 0u;
    frames[nframes].value2 = 0u;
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
        frames[nframes].type = m->type; /* the param's TYPE spelling */
        frames[nframes].is_param = 1u;
        frames[nframes].value2 = 0u;
        ++nframes;
        ++nparams;
        if (sym_add(syms, &nsyms, m->name, pid) != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
        }
    }

    /* round 17 — THE NESTED DEFS (language.md: a nested
     * definition is a node, not a closure): a def declared
     * INSIDE this def's body pre-mints its Face id (the id
     * order: the family mints before the children reference it)
     * and registers it in the module's fn-face table — the
     * body's calls to it bind live like every def call. The
     * nested def's own build walks when the PASS 1 loop reaches
     * its node (the def nodes hang under THIS def's node). */
    {
        mod_ctx_t *mc = (mod_ctx_t *)import_ctx;
        for (uint16_t j = d->body_start;
             j != LOWER_NONE && j < d->body_end && j < p->nnodes; ++j) {
            node_t *m = &p->nodes[j];
            if (m->parent != def || m->kind != NODE_DEF) {
                continue;
            }
            uint64_t nid = 0u;
            if (id_mint(b, &nid) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
            }
            if (m->value2 == 0u) {
                m->value2 = nid; /* the pre-minted Face id */
            }
            if (m->name < LOWER_MAX_SYMBOLS && mc != 0 && mc->fn_face_ids[m->name] == 0u) {
                mc->fn_face_ids[m->name] = nid;
                mc->has_fnface[m->name] = 1;
            }
        }
    }

    /* the body walk: locals mint ids as declared; temps mint as
     * needed; the stream builds */
    uint64_t last_word_obj = rec_id; /* the return answer object: the status */

    /* ----------------------------------------------------------------
     * THE STATEMENT WALK (round 16 — the recursive block emitter).
     * The stream builds through expr_fold (the postfix token
     * stack machine) and block_emit (the block recursion); every
     * statement shape the tour names lowers through them:
     *   - DECL/ASSIGN: the RHS folds into the target (a field.set
     *     or a value.copy; a bare local target value.copies)
     *   - IF/ELIF/ELSE: the chain — each arm's branch carries
     *     then = its block, else = the NEXT arm's condition (or
     *     the else block / the code after)
     *   - WHILE: cond steps at the top, branch(body, exit), the
     *     body, JUMP back to the cond — the loop's exit IS a
     *     branch (flow.md); the branch-back index is the loop
     *     top, the jump closes the cycle
     *   - REFUSE/RETURN: as the subset carried them; RETURN's
     *     expression folds (a call rides the live bind)
     * ---------------------------------------------------------------- */
    {
        dbuild_t db;
        db.b = b;
        db.p = p;
        db.def = def;
        db.fields = fields;
        db.nfields = nfields;
        db.syms = syms;
        db.nsyms = nsyms;
        db.frames = frames;
        db.nframes = &nframes;
        db.import_face_of = import_face_of;
        db.import_ctx = import_ctx;
        db.out = out;
        db.def_face_id = face_id;
        db.def_impl_id = impl_id;
        db.status_id = status_id;
        db.mc = (mod_ctx_t *)import_ctx;
        db.s = &s;
        uint64_t r = block_emit(&db, d->body_start, d->body_end, def);
        if (r != 0u) {
            return r;
        }
        nsyms = db.nsyms;
    }
    (void)last_word_obj;
    /* a stream that never returned: the implicit return (the
     * run's law) — add it so the last step is a return */
    if (s.n == 0u || s.words[s.n - 1u] != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN) {
        st_return(&s);
    }
    if (!s.ok) {
        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
    }

    /* ---- the Face (a module child, or the OWNER'S child when
     * the def hangs under a class/def — round 17's owner law) ---- */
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
        /* the nested def's PRE-MINTED Face id (the id order: the
         * outer body's calls named it before this node walked) */
        uint64_t use_id = (d->value2 != 0u) ? d->value2 : face_id;
        if (child_lay(
                b,
                (face_parent_off != 0u || face_parent_id != 0u) ? face_parent_off : b->module_off,
                (face_parent_off != 0u || face_parent_id != 0u) ? face_parent_id : b->module_id,
                (face_bag != 0) ? face_bag : &b->mod_bag, use_id, p->names[d->name],
                0u, 0, 0u, extra, 3u, &fid, &foff
            )
            != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
        }
        if (out->first_fn_face_id == 0u) {
            out->first_fn_face_id = face_id;
            out->first_fn_impl_id = impl_id;
        }
        if (out_face_id != 0) {
            *out_face_id = face_id;
        }
        face_id = use_id; /* the nested pre-mint carries onward */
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
        /* ROUND CH — the circle words (threaded by obj_lay's pass) */
        spec.words[w].caps_k = 2u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
        spec.words[w].value = 0u;
        ++w;
        spec.words[w].caps_k = 2u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
        spec.words[w].value = 0u;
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
        /* round N1: the constructor instance scratch rides THIS
         * call's stack — one instance's words at a time */
        uint8_t inst_buf[256];
        for (unsigned i = 0u; i < nframes; ++i) {
            const char *nm = (frames[i].name != LOWER_NONE) ? p->names[frames[i].name] : 0;
            uint64_t fid = 0u;
            size_t foff = 0u;
            uint64_t word = 0u;
            if (i == 0u) {
                word = d->value; /* the recursion clause word */
            } else if (frames[i].name == LOWER_NONE && frames[i].off != 0u) {
                /* a translator LITERAL temp: the number word the
                 * fold stored (a hex or decimal literal lowers to
                 * a value object whose payload IS the number) */
                word = (uint64_t)frames[i].off;
            }
            const uint8_t *payload = (const uint8_t *)&word;
            /* THE PARAM'S TYPE (round 16 — the head prints it):
             * a param frame carries layout.ref.face naming its
             * declared type's Face (the scalar through the
             * module's imports; the struct Face through the
             * module's own children) — the same pin a field
             * carries, on the frame object */
            uint64_t param_face = 0u;
            pymergetic_rxf_intrinsic_core_make_word_t extra_f[1];
            unsigned nextra = 0u;
            if (frames[i].type != LOWER_NONE) { /* params AND typed locals */
                uint64_t cur = b->mod_bag.head;
                for (uint64_t c = 0u; c < b->mod_bag.count && cur != 0u; ++c) {
                    size_t coff = 0u;
                    if (pymergetic_rxf_intrinsic_index_lookup(
                            b->band, b->band_len, cur, &coff
                        )
                        != 0) {
                        break;
                    }
                    pymergetic_rxf_intrinsic_core_layout_t lay;
                    if (pymergetic_rxf_intrinsic_core_layout_read(
                            pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff), &lay
                        )
                        != 0) {
                        break;
                    }
                    if (lay.name_bytes == c_strlen(p->names[frames[i].type])) {
                        uint8_t nbuf[256];
                        int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                            pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff),
                            pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
                        );
                        if (got > 0
                            && c_streq(p->names[frames[i].type], nbuf, (size_t)got) == 1) {
                            if (type_face_of(b->band, coff, &param_face) == 0) {
                                break;
                            }
                        }
                    }
                    if (pymergetic_rxf_intrinsic_core_word_get(
                            pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff), 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                        )
                        != 0) {
                        break;
                    }
                }
                if (param_face == 0u) {
                    /* the struct type: the module's own Face child
                     * of that name answers its OWN id */
                    /* (the import walk above answers scalars; a
                     * struct Face child has no type.face prefix —
                     * walk by name) */
                    param_face = 0u; /* the struct case: the walk below */
                }
            }
            if (frames[i].type != LOWER_NONE && param_face == 0u) {
                /* the struct-typed param: the module's Face child
                 * named by the type spelling (CamelCase -> the
                 * lowercase Face) */
                char lname[LOWER_MAX_NAME];
                const char *tnm = p->names[frames[i].type];
                size_t tnl = c_strlen(tnm);
                if (tnl < sizeof(lname)) {
                    for (size_t c = 0u; c < tnl; ++c) {
                        lname[c] = (char)lower_byte((uint8_t)tnm[c]);
                    }
                    lname[tnl] = '\0';
                    uint64_t cur = b->mod_bag.head;
                    for (uint64_t c = 0u; c < b->mod_bag.count && cur != 0u; ++c) {
                        size_t coff = 0u;
                        if (pymergetic_rxf_intrinsic_index_lookup(
                                b->band, b->band_len, cur, &coff
                            )
                            != 0) {
                            break;
                        }
                        pymergetic_rxf_intrinsic_core_layout_t lay;
                        if (pymergetic_rxf_intrinsic_core_layout_read(
                                pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff), &lay
                            )
                            != 0) {
                            break;
                        }
                        if (lay.name_bytes == tnl) {
                            uint8_t nbuf[256];
                            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                                pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff),
                                pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
                            );
                            if (got > 0
                                && c_streq(lname, nbuf, (size_t)got) == 1) {
                                param_face = cur;
                                break;
                            }
                        }
                        if (pymergetic_rxf_intrinsic_core_word_get(
                                pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff), 3u,
                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                            )
                            != 0) {
                            break;
                        }
                    }
                }
            }
            if (frames[i].type != LOWER_NONE && param_face == 0u) {
                /* round 17 — the TEMPLATE route: the param/local
                 * typed to an instantiated type (List<u8>) goes
                 * through the shared resolver — the first use
                 * lays the instantiated Face (same arguments,
                 * same object), the pin names it */
                param_face = type_face_resolve(
                    b, p, (mod_ctx_t *)import_ctx, frames[i].type, out
                );
            }
            if (param_face != 0u) {
                extra_f[0].caps_k = 5u;
                extra_f[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE;
                extra_f[0].value = param_face;
                nextra = 1u;
            }
            /* round 17 — THE INSTANCE FRAME (is_param == 2): the
             * constructor-as-make law's object — the payload IS
             * the instance's words (the type's layout.width
             * bytes: the field defaults, the ctor args written
             * at the field offsets), the type.face prefix names
             * the constructed type's Face. The stream value.copies
             * the instance into the local the DECL names (the
             * instance IS the value: the id word). */
            if (frames[i].is_param == 2u && frames[i].type != LOWER_NONE) {
                /* the constructed type's Face: the module's Face
                 * child of the lowercase spelling (the class/
                 * struct law) — or the class table */
                uint64_t ctype_face = 0u;
                {
                    mod_ctx_t *mc = (mod_ctx_t *)import_ctx;
                    if (frames[i].type < LOWER_MAX_SYMBOLS && mc != 0
                        && mc->has_class[frames[i].type]) {
                        ctype_face = mc->class_face[frames[i].type];
                    }
                }
                if (ctype_face == 0u) {
                    char lname[LOWER_MAX_NAME];
                    camel_lower(p->names[frames[i].type], lname, sizeof(lname));
                    uint64_t cur = b->mod_bag.head;
                    for (uint64_t c = 0u; c < b->mod_bag.count && cur != 0u; ++c) {
                        size_t coff = 0u;
                        if (pymergetic_rxf_intrinsic_index_lookup(
                                b->band, b->band_len, cur, &coff
                            )
                            != 0) {
                            break;
                        }
                        pymergetic_rxf_intrinsic_core_layout_t lay;
                        if (pymergetic_rxf_intrinsic_core_layout_read(
                                pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff), &lay
                            )
                            != 0) {
                            break;
                        }
                        if (lay.name_bytes == c_strlen(lname)) {
                            uint8_t nbuf[256];
                            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                                pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff),
                                pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
                            );
                            if (got > 0 && c_streq(lname, nbuf, (size_t)got) == 1) {
                                ctype_face = cur;
                                break;
                            }
                        }
                        if (pymergetic_rxf_intrinsic_core_word_get(
                                pymergetic_rxf_intrinsic_core_ptr_add(b->band, coff), 3u,
                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                            )
                            != 0) {
                            break;
                        }
                    }
                }
                if (ctype_face != 0u) {
                    /* the type's Impl: the width + the field
                     * pairs (the offsets) + the field objects
                     * (the class defaults ride the class frame
                     * `default.<field>` objects; the ctor args
                     * ride the frame record's packed words) */
                    size_t tf_off = 0u;
                    if (pymergetic_rxf_intrinsic_index_lookup(
                            b->band, b->band_len, ctype_face, &tf_off
                        )
                        == 0) {
                        pymergetic_rxf_intrinsic_core_layout_t tflay;
                        if (pymergetic_rxf_intrinsic_core_layout_read(
                                pymergetic_rxf_intrinsic_core_ptr_add(b->band, tf_off), &tflay
                            )
                            == 0) {
                            size_t place = 0u;
                            if (pymergetic_rxf_intrinsic_core_word_place(
                                    &tflay, 4u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                    &place
                                )
                                == 0) {
                                uint64_t timpl =
                                    pymergetic_rxf_intrinsic_core_word_read(
                                        pymergetic_rxf_intrinsic_core_ptr_add(
                                            b->band, tf_off + place
                                        ),
                                        8u
                                    );
                                size_t ti_off = 0u;
                                if (pymergetic_rxf_intrinsic_index_lookup(
                                        b->band, b->band_len, timpl, &ti_off
                                    )
                                    == 0) {
                                    pymergetic_rxf_intrinsic_core_layout_t tilay;
                                    if (pymergetic_rxf_intrinsic_core_layout_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                b->band, ti_off
                                            ),
                                            &tilay
                                        )
                                        == 0) {
                                        uint64_t width = 0u;
                                        uint64_t ifields_n = 0u;
                                        uint8_t tc5 =
                                            pymergetic_rxf_intrinsic_core_caps_get(
                                                &tilay.header, 5u
                                            );
                                        if ((tc5
                                             & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH)
                                                != 0u
                                            && pymergetic_rxf_intrinsic_core_word_place(
                                                   &tilay, 5u,
                                                   PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH,
                                                   &place
                                               )
                                                == 0) {
                                            width =
                                                pymergetic_rxf_intrinsic_core_word_read(
                                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                                        b->band, ti_off + place
                                                    ),
                                                    8u
                                                );
                                        }
                                        if ((tc5
                                             & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT)
                                                != 0u
                                            && pymergetic_rxf_intrinsic_core_word_place(
                                                   &tilay, 5u,
                                                   PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT,
                                                   &place
                                               )
                                                == 0) {
                                            ifields_n =
                                                pymergetic_rxf_intrinsic_core_word_read(
                                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                                        b->band, ti_off + place
                                                    ),
                                                    8u
                                                );
                                        }
                                        if (width != 0u && width <= 256u
                                            && ifields_n <= LOWER_MAX_FIELDS) {
                                            /* the instance payload: the
                                             * field words at the field
                                             * offsets — the DEFAULTS from
                                             * the class frame objects,
                                             * the CTOR ARGS over them (the
                                             * packed words of the frame
                                             * record) */
                                            for (size_t c2 = 0u; c2 < sizeof(inst_buf);
                                                 ++c2) {
                                                inst_buf[c2] = 0u;
                                            }
                                            /* the field pairs ride behind
                                             * the words (the same walk the
                                             * alias table does) */
                                            size_t pairs_at = ti_off + tilay.words_start
                                                             + tilay.words_len;
                                            {
                                                uint8_t c3b =
                                                    pymergetic_rxf_intrinsic_core_caps_get(
                                                        &tilay.header, 3u
                                                    );
                                                if ((c3b
                                                     & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT)
                                                        != 0u
                                                    && pymergetic_rxf_intrinsic_core_word_place(
                                                           &tilay, 3u,
                                                           PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT,
                                                           &place
                                                       )
                                                        == 0) {
                                                    uint64_t n =
                                                        pymergetic_rxf_intrinsic_core_word_read(
                                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                                b->band, ti_off + place
                                                            ),
                                                            8u
                                                        );
                                                    pairs_at += 16u * (size_t)n;
                                                }
                                            }
                                            /* the field pairs: (field id,
                                             * offset) — the DEFAULT words
                                             * land at the offsets; the
                                             * ctor args overwrite them at
                                             * run time (the field.set steps
                                             * the fold laid) */
                                            for (uint64_t f2 = 0u; f2 < ifields_n; ++f2) {
                                                uint64_t fidw =
                                                    pymergetic_rxf_intrinsic_core_word_read(
                                                        pymergetic_rxf_intrinsic_core_ptr_add(
                                                            b->band,
                                                            pairs_at + 16u * (size_t)f2
                                                        ),
                                                        8u
                                                    );
                                                uint64_t foffw =
                                                    pymergetic_rxf_intrinsic_core_word_read(
                                                        pymergetic_rxf_intrinsic_core_ptr_add(
                                                            b->band,
                                                            pairs_at + 16u * (size_t)f2 + 8u
                                                        ),
                                                        8u
                                                    );
                                                /* the field object: the
                                                 * width (the ref's Impl)
                                                 * and the class default
                                                 * (`default.<field>` under
                                                 * the Impl) */
                                                uint64_t fwidth = 8u;
                                                uint64_t fdefault = 0u;
                                                size_t fo_off = 0u;
                                                if (pymergetic_rxf_intrinsic_index_lookup(
                                                        b->band, b->band_len, fidw, &fo_off
                                                    )
                                                    == 0) {
                                                    pymergetic_rxf_intrinsic_core_layout_t
                                                        folay;
                                                    if (pymergetic_rxf_intrinsic_core_layout_read(
                                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                                b->band, fo_off
                                                            ),
                                                            &folay
                                                        )
                                                        == 0) {
                                                        /* the width: the ref's
                                                         * Impl hop */
                                                        size_t p2 = 0u;
                                                        if (pymergetic_rxf_intrinsic_core_word_place(
                                                                &folay, 5u,
                                                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL,
                                                                &p2
                                                            )
                                                            == 0) {
                                                            uint64_t rimpl =
                                                                pymergetic_rxf_intrinsic_core_word_read(
                                                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                                                        b->band, fo_off + p2
                                                                    ),
                                                                    8u
                                                                );
                                                            size_t ri_off = 0u;
                                                            if (pymergetic_rxf_intrinsic_index_lookup(
                                                                    b->band, b->band_len,
                                                                    rimpl, &ri_off
                                                                )
                                                                == 0) {
                                                                pymergetic_rxf_intrinsic_core_layout_t
                                                                    rilay;
                                                                if (pymergetic_rxf_intrinsic_core_layout_read(
                                                                        pymergetic_rxf_intrinsic_core_ptr_add(
                                                                            b->band, ri_off
                                                                        ),
                                                                        &rilay
                                                                    )
                                                                    == 0) {
                                                                    uint8_t rc5 =
                                                                        pymergetic_rxf_intrinsic_core_caps_get(
                                                                            &rilay.header, 5u
                                                                        );
                                                                    if ((rc5
                                                                         & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH)
                                                                            != 0u
                                                                        && pymergetic_rxf_intrinsic_core_word_place(
                                                                               &rilay, 5u,
                                                                               PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH,
                                                                               &p2
                                                                           )
                                                                            == 0) {
                                                                        fwidth =
                                                                            pymergetic_rxf_intrinsic_core_word_read(
                                                                                pymergetic_rxf_intrinsic_core_ptr_add(
                                                                                    b->band,
                                                                                    ri_off + p2
                                                                                ),
                                                                                8u
                                                                            );
                                                                    }
                                                                }
                                                            }
                                                        }
                                                        /* the class default: the
                                                         * `default.<name>`
                                                         * object under the type
                                                         * Impl — walk the Impl's
                                                         * bag for the name */
                                                        {
                                                            uint8_t fnbuf[96];
                                                            size_t fnl = 0u;
                                                            const char *prefixd =
                                                                "default.";
                                                            for (size_t c3 = 0u;
                                                                 prefixd[c3] != '\0';
                                                                 ++c3) {
                                                                fnbuf[fnl++] =
                                                                    (uint8_t)prefixd[c3];
                                                            }
                                                            if (folay.name_bytes
                                                                < sizeof(fnbuf) - fnl) {
                                                                int64_t got2 =
                                                                    pymergetic_rxf_intrinsic_core_bytes_get(
                                                                        pymergetic_rxf_intrinsic_core_ptr_add(
                                                                            b->band, fo_off
                                                                        ),
                                                                        pymergetic_rxf_intrinsic_core_bytes_name,
                                                                        fnbuf + fnl,
                                                                        sizeof(fnbuf) - fnl
                                                                    );
                                                                if (got2 > 0) {
                                                                    fnl += (size_t)got2;
                                                                }
                                                            }
                                                            uint64_t icur = 0u;
                                                            if (pymergetic_rxf_intrinsic_core_word_get(
                                                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                                                        b->band, ti_off
                                                                    ),
                                                                    3u,
                                                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD,
                                                                    &icur
                                                                )
                                                                == 0) {
                                                                uint64_t icount = 0u;
                                                                pymergetic_rxf_intrinsic_core_word_get(
                                                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                                                        b->band, ti_off
                                                                    ),
                                                                    3u,
                                                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT,
                                                                    &icount
                                                                );
                                                                for (uint64_t iw = 0u;
                                                                     iw < icount && icur != 0u;
                                                                     ++iw) {
                                                                    size_t io_off = 0u;
                                                                    if (pymergetic_rxf_intrinsic_index_lookup(
                                                                            b->band, b->band_len,
                                                                            icur, &io_off
                                                                        )
                                                                        != 0) {
                                                                        break;
                                                                    }
                                                                    pymergetic_rxf_intrinsic_core_layout_t
                                                                        ilay2;
                                                                    if (pymergetic_rxf_intrinsic_core_layout_read(
                                                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                                                b->band, io_off
                                                                            ),
                                                                            &ilay2
                                                                        )
                                                                        != 0) {
                                                                        break;
                                                                    }
                                                                    if (ilay2.name_bytes
                                                                        == fnl) {
                                                                        uint8_t ibuf[96];
                                                                        int64_t got3 =
                                                                            pymergetic_rxf_intrinsic_core_bytes_get(
                                                                                pymergetic_rxf_intrinsic_core_ptr_add(
                                                                                    b->band,
                                                                                    io_off
                                                                                ),
                                                                                pymergetic_rxf_intrinsic_core_bytes_name,
                                                                                ibuf,
                                                                                sizeof(ibuf)
                                                                            );
                                                                        if (got3 > 0
                                                                            && c_streq(
                                                                                   (const char
                                                                                        *)fnbuf,
                                                                                   ibuf,
                                                                                   fnl
                                                                               )
                                                                               == 1) {
                                                                            /* the
                                                                             * default's
                                                                             * word */
                                                                            pymergetic_rxf_intrinsic_core_layout_t
                                                                                dlay;
                                                                            if (pymergetic_rxf_intrinsic_core_layout_read(
                                                                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                                                                        b->band,
                                                                                        io_off
                                                                                    ),
                                                                                    &dlay
                                                                                )
                                                                                == 0
                                                                                && dlay.payload_bytes
                                                                                       >= 8u) {
                                                                                fdefault =
                                                                                    pymergetic_rxf_intrinsic_core_word_read(
                                                                                        pymergetic_rxf_intrinsic_core_ptr_add(
                                                                                            b->band,
                                                                                            io_off
                                                                                                + dlay.payload_off
                                                                                        ),
                                                                                        8u
                                                                                    );
                                                                            }
                                                                            break;
                                                                        }
                                                                    }
                                                                    if (pymergetic_rxf_intrinsic_core_word_get(
                                                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                                                b->band, io_off
                                                                            ),
                                                                            3u,
                                                                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT,
                                                                            &icur
                                                                        )
                                                                        != 0) {
                                                                        break;
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                                /* the default word at the
                                                 * offset */
                                                if (foffw + fwidth <= sizeof(inst_buf)) {
                                                    pymergetic_rxf_intrinsic_core_word_write(
                                                        inst_buf + foffw, 8u, fdefault
                                                    );
                                                }
                                            }
                                            /* the instance object: the
                                             * payload is the words, the
                                             * type.face names the
                                             * constructed type */
                                            {
                                                pymergetic_rxf_intrinsic_core_make_word_t
                                                    extra_i[1];
                                                extra_i[0].caps_k = 2u;
                                                extra_i[0].bit =
                                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
                                                extra_i[0].value = frames[i].id;
                                                /* rebuild through
                                                 * child_lay with the
                                                 * instance payload: the
                                                 * frame lay below re-lays —
                                                 * intercept: lay it here
                                                 * and skip the generic
                                                 * child_lay */
                                                {
                                                    pymergetic_rxf_intrinsic_core_make_t
                                                        ispec;
                                                    len_empty(&ispec.len);
                                                    ispec.len.type_face = ctype_face;
                                                    ispec.len.face_is_set = 1u;
                                                    ispec.len.payload = inst_buf;
                                                    ispec.len.payload_bytes = (size_t)width;
                                                    if (width < 256u) {
                                                        ispec.len.payload_short = 1u;
                                                    } else {
                                                        ispec.len.payload_long = 1u;
                                                    }
                                                    unsigned w2 = 0u;
                                                    ispec.words[w2].caps_k = 2u;
                                                    ispec.words[w2].bit =
                                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
                                                    ispec.words[w2].value = frames[i].id;
                                                    ++w2;
                                                    ispec.words[w2].caps_k = 3u;
                                                    ispec.words[w2].bit =
                                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV;
                                                    ispec.words[w2].value = frames[i].id;
                                                    ++w2;
                                                    ispec.words[w2].caps_k = 3u;
                                                    ispec.words[w2].bit =
                                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT;
                                                    ispec.words[w2].value = frames[i].id;
                                                    ++w2;
                                                    ispec.words[w2].caps_k = 3u;
                                                    ispec.words[w2].bit =
                                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
                                                    ispec.words[w2].value = impl_id;
                                                    ++w2;
                                                    ispec.nwords = w2;
                                                    ispec.pairs = 0;
                                                    ispec.pairs_bytes = 0u;
                                                    size_t ioff2 = 0u;
                                                    if (obj_lay(b, &ispec, &ioff2) != 0) {
                                                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                                                    }
                                                    if (bag_splice(
                                                            b, impl_off, frames[i].id,
                                                            (uint64_t)ioff2, &ibag
                                                        )
                                                        != 0) {
                                                        return PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                                                    }
                                                    frames[i].off = ioff2;
                                                }
                                                (void)extra_i;
                                                continue; /* the generic lay skips */
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (child_lay(
                    b, impl_off, impl_id, &ibag, frames[i].id, nm, 0u, payload, 8u,
                    (nextra != 0u) ? extra_f : 0, nextra, &fid, &foff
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

    /* THE WORKING STATE (round N1 — the floor goes reentrant): one
     * lowering's whole life lives on THIS call's stack — parse
     * (~35 KiB), lines (1.2 KiB), build (~80 B), the module facts
     * (~15 KiB). Two lowerings in one process touch two stacks
     * and race nothing; the seats' locks came out with these
     * statics. */
    parse_t p;
    line_t lines[LOWER_MAX_LINES];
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
    build_t b;
    memset(&b, 0, sizeof(b));
    b.band = band;
    b.band_len = band_len;
    b.io_frontier = io_frontier;
    b.p = &p;
    b.module_id = module_id;
    b.module_off = module_off;
    b.refuse = 0u;
    b.nobjects = 0u;
    /* ROUND CH — the circle's cursor: the root's identity.prev
     * names the newest minted id (the mint's own cursor word —
     * next.h's mint_last); a root without the word (the pre-circle
     * shape) keeps its old law exactly: the door lays without the
     * circle words, the honest, never-silent downgrade. */
    b.circle_last = 0u;
    b.circle_on =
        (pymergetic_rxf_intrinsic_index_mint_last(band, band_len, &b.circle_last) == 0) ? 1 : 0;
    if (bag_read(&b, module_off, &b.mod_bag) != 0) {
        return -1;
    }

    mod_ctx_t mc;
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
        case NODE_NOTE:
        case NODE_BLOCKNOTE: {
            /* the note (line and block shapes share the lay: ONE
             * unnamed payload child of the module — the block note
             * carries the trimmed multi-line payload) */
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
             * band's tree (find), the Face id rides type.face.
             * THE NAMING LAW (round 17): the text's import name
             * is CamelCase (Option, List), the band path is
             * lowercase (option, list) — the find walks the
             * LOWERCASED spelling; the import OBJECT keeps the
             * text's name (the print door writes it back). */
            char path_name[LOWER_MAX_PATH + LOWER_MAX_NAME + 2u];
            size_t at = 0u;
            for (uint16_t c = 0u; c < n->text_len; ++c) {
                path_name[at++] = p.texts[n->text_at + c];
            }
            path_name[at++] = '.';
            {
                const char *nm = p.names[n->name];
                for (size_t c = 0u; nm[c] != '\0' && at < sizeof(path_name); ++c) {
                    path_name[at++] = (char)lower_byte((uint8_t)nm[c]);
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
            /* ROUND LX — the imported CALLEE registration: the
             * name now resolves as a call target too (the lay
             * doors' own Faces — the writer's CALL steps name
             * the doors, never a stub def of this module) */
            if (n->name < LOWER_MAX_SYMBOLS) {
                mc.import_face[n->name] = face_id;
                mc.has_import[n->name] = 1;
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
                /* ROUND CH — the circle words (threaded by obj_lay's pass) */
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
                spec.words[w].value = 0u;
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
        case NODE_ENUM: {
            /* THE ENUM (round 16 — language.md: enum members are
             * value objects): a type Face (the lowercase name —
             * the naming law) + its first Impl; each member lays
             * a NAMED VALUE OBJECT under the Impl, its payload
             * word the member's number, its type.face the enum's
             * OWN Face (Dir.upstream resolves to the member
             * object; the equality with p.direction compares the
             * member's word). */
            uint64_t face_id = 0u;
            uint64_t impl_id = 0u;
            if (id_mint(&b, &face_id) != 0 || id_mint(&b, &impl_id) != 0) {
                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                out->nobjects = 0u;
                return 0;
            }
            /* the lowercase Face name */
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
            /* the Face: a module child with the edition ring */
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
                        &b, module_off, module_id, &b.mod_bag, face_id, lname, 0u, 0, 0u,
                        extra, 3u, &fid, &foff
                    )
                    != 0) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                    out->nobjects = 0u;
                    return 0;
                }
            }
            /* the Impl: the empty bag; the members splice in */
            size_t impl_off = 0u;
            {
                pymergetic_rxf_intrinsic_core_make_t spec;
                len_empty(&spec.len);
                unsigned w = 0u;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
                spec.words[w].value = impl_id;
                ++w;
                /* ROUND CH — the circle words (threaded by obj_lay's pass) */
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
                spec.words[w].value = face_id;
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
                spec.words[w].value = 0u;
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
                spec.nwords = w;
                spec.pairs = 0;
                spec.pairs_bytes = 0u;
                if (obj_lay(&b, &spec, &impl_off) != 0) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                    out->nobjects = 0u;
                    return 0;
                }
            }
            /* the member objects under the Impl */
            {
                bag_t ibag;
                ibag.head = 0u;
                ibag.count = 0u;
                for (uint16_t f = n->body_start;
                     f != LOWER_NONE && f < n->body_end && f < p.nnodes; ++f) {
                    if (p.nodes[f].parent != i || p.nodes[f].kind != NODE_MEMBER) {
                        continue;
                    }
                    uint64_t mid = 0u;
                    size_t moff = 0u;
                    uint64_t word = p.nodes[f].value;
                    if (child_lay(
                            &b, impl_off, impl_id, &ibag, 0u, p.names[p.nodes[f].name], face_id,
                            (const uint8_t *)&word, 8u, 0, 0u, &mid, &moff
                        )
                        != 0) {
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                        out->nobjects = 0u;
                        return 0;
                    }
                    if (p.nodes[f].name < LOWER_MAX_SYMBOLS) {
                        mc.member_objs[p.nodes[f].name] = mid;
                        mc.has_member[p.nodes[f].name] = 1;
                    }
                }
                /* the enum's doc child under the Impl */
                {
                    uint16_t doc_node = LOWER_NONE;
                    for (uint16_t j2 = (uint16_t)(i + 1u); j2 < p.nnodes; ++j2) {
                        if (p.nodes[j2].kind == NODE_DOC && p.nodes[j2].parent == i) {
                            doc_node = j2;
                            break;
                        }
                    }
                    if (doc_node != LOWER_NONE) {
                        uint64_t did = 0u;
                        size_t doff = 0u;
                        if (child_lay(
                                &b, impl_off, impl_id, &ibag, 0u, "doc", 0u,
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
            }
            if (n->name < LOWER_MAX_SYMBOLS) {
                mc.enum_faces[n->name] = face_id;
            }
            break;
        }
        case NODE_FNBIND: {
            /* THE BARE FN BINDING (round 16): Fn<SIG> NAME =
             * DEF_NAME — a named value object under the module
             * whose payload word references the bound def's FACE
             * id. The binding lays AFTER the defs (PASS 1 walks
             * source order — a binding that names a def the text
             * laid later resolves on the SECOND pass below). */
            /* the bound def's Face: walk the module's bag for the
             * def Face of that name — the def laid already when
             * the binding follows it (echo.rx's measure names
             * length_of, laid before) */
            uint64_t bound_face = 0u;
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
                    if (lay.name_bytes == c_strlen(p.names[n->rhs])) {
                        uint8_t nbuf[256];
                        int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                            band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf,
                            sizeof(nbuf)
                        );
                        if (got > 0
                            && c_streq(p.names[n->rhs], nbuf, (size_t)got) == 1) {
                            /* the Face of that name: its current
                             * word answers the def's Impl — the
                             * FACE id itself is `cur` */
                            bound_face = cur;
                            break;
                        }
                    }
                    if (pymergetic_rxf_intrinsic_core_word_get(
                            band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                        )
                        != 0) {
                        return -1;
                    }
                }
            }
            if (bound_face == 0u) {
                /* a forward binding: lay the object with the word
                 * 0 now; PASS 2 patches it below (the honest law:
                 * the binding must name a def of THIS module) */
            }
            uint64_t id = 0u;
            size_t off = 0u;
            uint64_t word = bound_face;
            if (child_lay(
                    &b, module_off, module_id, &b.mod_bag, 0u, p.names[n->name], 0u,
                    (const uint8_t *)&word, 8u, 0, 0u, &id, &off
                )
                != 0) {
                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                out->nobjects = 0u;
                return 0;
            }
            if (n->name < LOWER_MAX_SYMBOLS) {
                mc.fnbind_ids[n->name] = id;
                mc.has_fnbind[n->name] = 1;
            }
            /* remember the pair for the PASS 2 patch (name idx of
             * the binding, name idx of the bound def) */
            if (n->name < LOWER_MAX_SYMBOLS && bound_face == 0u) {
                mc.fn_face_ids[n->name] = 0u; /* the marker: patch below */
                /* the bound def's name rides the rhs — store the
                 * binding's object id for the patch walk */
                mc.refuse_words[n->name] = id; /* reuse the slot as the patch table */
                mc.has_word[n->name] = 2;      /* the patch marker (2: a fnbind patch) */
            }
            break;
        }
        case NODE_DEF: {
            /* the def: the stream build + the objects. Round 17:
             * the OWNER CONTEXT — a def whose parent is a class
             * node lays its Face under the CLASS'S Impl (the
             * method law), a def whose parent is another def
             * lays under the OUTER def's Impl (the nested-def
             * law); a module-level def keeps the round 16 shape.
             * The nested def's Face id rode value2 (pre-minted
             * before the outer body built). */
            uint64_t def_face = 0u;
            uint64_t r = 0u;
            {
                uint16_t owner = n->parent;
                int owner_is_module = 0;
                if (owner == LOWER_NONE) {
                    owner_is_module = 1;
                } else if (p.nodes[owner].kind != NODE_CLASS
                          && p.nodes[owner].kind != NODE_DEF) {
                    owner_is_module = 1; /* a stray parent: the module shape */
                }
                if (owner_is_module) {
                    r = def_lower(
                        &b, &p, i, module_id, mc.fields, mc.nfields, mod_name_obj, &mc, out,
                        &def_face
                    );
                } else {
                    /* the owner's Impl: the laid Impl of the
                     * class/def node — find it through the node's
                     * registered Impl id (the class build stored
                     * impl_off2; the def nodes carry their Impl in
                     * value2's partner — walk the band: the owner's
                     * Face id answers current, the simplest lawful
                     * route is the id the build recorded) */
                    uint64_t oface = 0u;
                    uint64_t oimpl = 0u;
                    size_t oimpl_off = 0u;
                    int have = 0;
                    if (p.nodes[owner].kind == NODE_CLASS) {
                        /* the class node's Impl id: the class
                         * build recorded it in value2 (the same
                         * pre-mint channel the nested defs use) */
                        oimpl = p.nodes[owner].value2;
                        (void)oface;
                        have = (oimpl != 0u);
                    } else {
                        /* an outer def: its Impl id answered by
                         * the fn table — the def's Face current */
                        if (p.nodes[owner].name < LOWER_MAX_SYMBOLS
                            && mc.has_fnface[p.nodes[owner].name]) {
                            uint64_t pface = mc.fn_face_ids[p.nodes[owner].name];
                            if (pface != 0u
                                && pymergetic_rxf_intrinsic_index_lookup(
                                       band, band_len, pface, &oimpl_off
                                   )
                                   == 0) {
                                pymergetic_rxf_intrinsic_core_layout_t play;
                                if (pymergetic_rxf_intrinsic_core_layout_read(
                                        pymergetic_rxf_intrinsic_core_ptr_add(band, oimpl_off),
                                        &play
                                    )
                                    == 0) {
                                    size_t place = 0u;
                                    if (pymergetic_rxf_intrinsic_core_word_place(
                                            &play, 4u,
                                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                            &place
                                        )
                                        == 0) {
                                        oimpl = pymergetic_rxf_intrinsic_core_word_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                band, oimpl_off + place
                                            ),
                                            8u
                                        );
                                        have = (oimpl != 0u);
                                    }
                                }
                            }
                        }
                    }
                    if (have) {
                        size_t own_off = 0u;
                        if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, oimpl, &own_off)
                            != 0) {
                            return -1;
                        }
                        bag_t obag;
                        if (bag_read(&b, own_off, &obag) != 0) {
                            return -1;
                        }
                        r = def_lower_owned(
                            &b, &p, i, mc.fields, mc.nfields, mod_name_obj, &mc, out, &def_face,
                            own_off, oimpl, &obag
                        );
                    } else {
                        /* the owner's Impl is not laid yet: the
                         * module shape (the honest fallback — a
                         * nested def under an unbuilt owner rides
                         * the module bag this round) */
                        r = def_lower(
                            &b, &p, i, module_id, mc.fields, mc.nfields, mod_name_obj, &mc, out,
                            &def_face
                        );
                    }
                }
            }
            if (r != 0u) {
                out->refuse = r;
                out->nobjects = 0u;
                return 0;
            }
            /* register the def's Face id by name (the live-bind
             * target of the module's own calls — hop's tail
             * recursion and handle's span ride it) */
            if (p.nodes[i].name < LOWER_MAX_SYMBOLS && def_face != 0u) {
                mc.fn_face_ids[p.nodes[i].name] = def_face;
                mc.has_fnface[p.nodes[i].name] = 1;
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
        case NODE_CLASS: {
            /* THE CLASS BUILD (round 17 — the instance law): the
             * class lays the same family a struct lays — a type
             * Face (the lowercase name) + its first Impl
             * (layout.width, layout.field.count + the pairs) +
             * the field objects — grown with: the Impl's
             * type.face = pymergetic.rxf.types.class (the Face
             * 34 of the seed's catalog — what an object IS), the
             * field markers (const/static/weak bitmask), the
             * field DEFAULTS, the NESTED classes, and the
             * METHODS. A NESTED class node (its parent is a
             * class) SKIPS here — the outer class's build laid
             * its family (the id order: the pre-minted Face, the
             * nested build); walking it again would lay a
             * duplicate under the module. */
            if (n->parent != LOWER_NONE
                && (p.nodes[n->parent].kind == NODE_CLASS
                    || p.nodes[n->parent].kind == NODE_DEF)) {
                break; /* the nested build already ran */
            }
            uint64_t face_id = 0u;
            uint64_t impl_id = 0u;
            if (id_mint(&b, &face_id) != 0 || id_mint(&b, &impl_id) != 0) {
                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                out->nobjects = 0u;
                return 0;
            }
            /* the children of the class node: fields, nested
             * classes, methods — in source order; the fields
             * mint their ids first (the Face-before-children law
             * of the id order), the nested classes and methods
             * mint their own families when their node walks */
            uint64_t field_ids[LOWER_MAX_FIELDS];
            unsigned nf = 0u;
            uint64_t offset = 0u;
            /* round 17 — THE NESTED CLASS PRE-MINT (the id order
             * and the type law): a nested class's Face id mints
             * BEFORE the outer class's field walk — the outer
             * fields typed to the nested class resolve through
             * the class table (the table registers the id now;
             * the Face lays when the nested class's node walks
             * below) */
            for (uint16_t c2 = n->body_start;
                 c2 != LOWER_NONE && c2 < n->body_end && c2 < p.nnodes; ++c2) {
                if (p.nodes[c2].parent != i || p.nodes[c2].kind != NODE_CLASS) {
                    continue;
                }
                if (p.nodes[c2].value2 == 0u) {
                    uint64_t pre = 0u;
                    if (id_mint(&b, &pre) != 0) {
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                        out->nobjects = 0u;
                        return 0;
                    }
                    p.nodes[c2].value2 = pre | PRE_MINT_MARK;
                    if (p.nodes[c2].name < LOWER_MAX_SYMBOLS) {
                        mc.class_face[p.nodes[c2].name] = pre;
                        mc.has_class[p.nodes[c2].name] = 1;
                    }
                }
            }
            /* ROUND IN — THE BASES (the inheritance axis): every
             * base of `class Echo(Base1, Base2):` resolves NOW, at
             * build time, through the module scope — the same
             * resolution a field type walks (type_face_resolve:
             * the class table first, then the module's import
             * children, then the module bag), then the Face's
             * version.face.current names the live Impl. THE
             * STREAMING LAW: a base defined LATER in the same
             * module does not resolve (no backpatching of pairs) —
             * the refuse is honest TYPE. A base that resolves to
             * itself (`class A(A):`) refuses (the cycle law). The
             * resolution happens BEFORE any object lays: the
             * transaction never starts half. */
            uint64_t base_faces[LOWER_MAX_BASES];
            uint64_t base_impls[LOWER_MAX_BASES];
            unsigned nbases = 0u;
            if (n->text_at != LOWER_NONE && n->text_len != 0u) {
                nbases = n->text_len;
                if (nbases > LOWER_MAX_BASES) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    out->nobjects = 0u;
                    return 0;
                }
                for (unsigned bi = 0u; bi < nbases; ++bi) {
                    uint16_t bname = (uint16_t)((uint8_t)p.texts[n->text_at + bi * 2u]
                                                | ((uint16_t)(uint8_t)p.texts[n->text_at + bi * 2u + 1u]
                                                    << 8));
                    uint64_t bface = type_face_resolve(&b, &p, &mc, bname, out);
                    if (bface == 0u || bface == face_id) {
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                        out->nobjects = 0u;
                        return 0; /* unresolved, or `class A(A):` — the self cycle */
                    }
                    /* the live Impl: the Face's version.face.current */
                    uint64_t bimpl = 0u;
                    {
                        size_t bf_off = 0u;
                        if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, bface, &bf_off)
                            != 0) {
                            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                            out->nobjects = 0u;
                            return 0;
                        }
                        pymergetic_rxf_intrinsic_core_layout_t bflay;
                        if (pymergetic_rxf_intrinsic_core_layout_read(
                                pymergetic_rxf_intrinsic_core_ptr_add(band, bf_off), &bflay
                            )
                            != 0) {
                            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                            out->nobjects = 0u;
                            return 0;
                        }
                        uint8_t bc4 = pymergetic_rxf_intrinsic_core_caps_get(&bflay.header, 4u);
                        if ((bc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT)
                            == 0u) {
                            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                            out->nobjects = 0u;
                            return 0; /* the base Face carries no live Impl */
                        }
                        size_t place = 0u;
                        if (pymergetic_rxf_intrinsic_core_word_place(
                                &bflay, 4u,
                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place
                            )
                            != 0) {
                            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                            out->nobjects = 0u;
                            return 0;
                        }
                        bimpl = pymergetic_rxf_intrinsic_core_word_read(
                            pymergetic_rxf_intrinsic_core_ptr_add(band, bf_off + place), 8u
                        );
                        if (bimpl == 0u || bimpl == impl_id) {
                            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                            out->nobjects = 0u;
                            return 0;
                        }
                    }
                    base_faces[bi] = bface;
                    base_impls[bi] = bimpl;
                }
            }
            /* the class's OWN fieldref table (round 17's registry:
             * the struct keeps mc.fields; every class publishes its
             * table into the registry — the method bodies scan them
             * by name through field_of) */
            fieldref_t *frefs = mc.class_fields[mc.nclass_tables];
            unsigned frefs_n = 0u;
            /* PASS A: the fields (the layout arithmetic) */
            for (uint16_t f = n->body_start;
                 f != LOWER_NONE && f < n->body_end && f < p.nnodes; ++f) {
                if (p.nodes[f].parent != i || p.nodes[f].kind != NODE_FIELD) {
                    continue;
                }
                if (nf >= LOWER_MAX_FIELDS) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                    out->nobjects = 0u;
                    return 0;
                }
                if (id_mint(&b, &field_ids[nf]) != 0) {
                    out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                    out->nobjects = 0u;
                    return 0;
                }
                frefs[frefs_n].name = p.nodes[f].name;
                frefs[frefs_n].width = 8u; /* patched below (the width law) */
                frefs[frefs_n].offset = 0u; /* patched below */
                frefs[frefs_n].field_obj = field_ids[nf];
                frefs[frefs_n].type_face = 0u;
                ++frefs_n;
                ++nf;
            }
            /* the width law: every field rides the width of its
             * declared type — a scalar through the seed's
             * layout.width, a struct/class through the laid
             * Impl's layout.width, a reference (weak, a nested
             * instance, a template) rides 8 (an id word — the
             * reference law: a typed slot holds the instance id);
             * the offsets follow the declared order */
            uint64_t widths[LOWER_MAX_FIELDS];
            {
                unsigned fi = 0u;
                uint64_t run = 0u;
                for (uint16_t f = n->body_start;
                     f != LOWER_NONE && f < n->body_end && f < p.nnodes; ++f) {
                    if (p.nodes[f].parent != i || p.nodes[f].kind != NODE_FIELD) {
                        continue;
                    }
                    uint64_t tface = type_face_resolve(&b, &p, &mc, p.nodes[f].type, out);
                    uint64_t width = 8u; /* the reference word default */
                    if (tface != 0u) {
                        /* the type's Impl: a scalar carries
                         * layout.width; a struct/class carries
                         * its instance width; a template Impl
                         * carries none — a reference word */
                        size_t tf_off = 0u;
                        if (pymergetic_rxf_intrinsic_index_lookup(
                                band, band_len, tface, &tf_off
                            )
                            == 0) {
                            pymergetic_rxf_intrinsic_core_layout_t tflay;
                            if (pymergetic_rxf_intrinsic_core_layout_read(
                                    pymergetic_rxf_intrinsic_core_ptr_add(band, tf_off), &tflay
                                )
                                == 0) {
                                uint8_t tc4 =
                                    pymergetic_rxf_intrinsic_core_caps_get(&tflay.header, 4u);
                                if ((tc4
                                     & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT)
                                    != 0u) {
                                    size_t place = 0u;
                                    if (pymergetic_rxf_intrinsic_core_word_place(
                                            &tflay, 4u,
                                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                            &place
                                        )
                                        == 0) {
                                        uint64_t timpl =
                                            pymergetic_rxf_intrinsic_core_word_read(
                                                pymergetic_rxf_intrinsic_core_ptr_add(
                                                    band, tf_off + place
                                                ),
                                                8u
                                            );
                                        size_t ti_off = 0u;
                                        if (pymergetic_rxf_intrinsic_index_lookup(
                                                band, band_len, timpl, &ti_off
                                            )
                                            == 0) {
                                            pymergetic_rxf_intrinsic_core_layout_t tilay;
                                            if (pymergetic_rxf_intrinsic_core_layout_read(
                                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                                        band, ti_off
                                                    ),
                                                    &tilay
                                                )
                                                == 0) {
                                            uint8_t tc5 = pymergetic_rxf_intrinsic_core_caps_get(
                                                &tilay.header, 5u
                                            );
                                            if ((tc5
                                                 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH)
                                                != 0u
                                                && pymergetic_rxf_intrinsic_core_word_place(
                                                       &tilay, 5u,
                                                       PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH,
                                                       &place
                                                   )
                                                    == 0) {
                                                uint64_t w =
                                                    pymergetic_rxf_intrinsic_core_word_read(
                                                        pymergetic_rxf_intrinsic_core_ptr_add(
                                                            band, ti_off + place
                                                        ),
                                                        8u
                                                    );
                                                if (w != 0u && w <= 8u) {
                                                    width = w; /* a scalar or a small struct */
                                                }
                                                /* else: a wide
                                                 * struct — a
                                                 * reference word
                                                 * (the honest
                                                 * instance law
                                                 * this round:
                                                 * fields hold ids) */
                                            }
                                        }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    widths[fi] = width;
                    /* the class's own table row: the width and
                     * offset the method bodies read through the
                     * registry */
                    frefs[frefs_n].width = (width <= 8u) ? (uint8_t)width : 8u;
                    frefs[frefs_n].offset = run;
                    frefs[frefs_n].type_face = tface;
                    ++frefs_n;
                    run += width;
                    ++fi;
                }
            }
            for (unsigned f = 0u; f < nf; ++f) {
                offset += widths[f];
            }
            /* publish the table into the registry (the field rows
             * are complete — the width law patched them) */
            mc.field_tables[mc.nfield_tables] = frefs;
            mc.field_table_n[mc.nfield_tables] = frefs_n;
            ++mc.nfield_tables;
            ++mc.nclass_tables;
            /* the Face: the lowercase name, a module child */
            {
                char lname[LOWER_MAX_NAME];
                camel_lower(p.names[n->name], lname, sizeof(lname));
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
            if (n->name < LOWER_MAX_SYMBOLS) {
                mc.class_face[n->name] = face_id;
                mc.has_class[n->name] = 1;
            }
            /* the Impl: the class layout + the type.face naming
             * pymergetic.rxf.types.class (the seed's Face 34 —
             * resolve through the tree, the import law) */
            size_t impl_off2 = 0u;
            {
                uint64_t class_type_face = 0u;
                {
                    size_t ctf_off = 0u;
                    if (pymergetic_rxf_intrinsic_core_find(
                            band, band_len,
                            (const uint8_t *)"pymergetic.rxf.types.class",
                            c_strlen("pymergetic.rxf.types.class"), &ctf_off
                        )
                        != 0) {
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME;
                        out->nobjects = 0u;
                        return 0;
                    }
                    pymergetic_rxf_intrinsic_core_layout_t clay;
                    if (pymergetic_rxf_intrinsic_core_layout_read(
                            pymergetic_rxf_intrinsic_core_ptr_add(band, ctf_off), &clay
                        )
                        != 0) {
                        return -1;
                    }
                    size_t place = 0u;
                    if (pymergetic_rxf_intrinsic_core_word_place(
                            &clay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
                        )
                        != 0) {
                        return -1;
                    }
                    class_type_face = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, ctf_off + place), 8u
                    );
                }
                {
                    pymergetic_rxf_intrinsic_core_make_t spec;
                    len_empty(&spec.len);
                    /* ROUND IN — THE PAIRS SPAN (bit-map.md's law):
                     * the inherit Face+Impl pairs ride FIRST, then
                     * the field pairs — the pairs_len walk reads
                     * them in the spec table's bit order (inherit
                     * 16/entry at caps 3 bit 6 before the field
                     * pairs at caps 5 bit 3), the caller hands ONE
                     * contiguous span. */
                    uint8_t pairs[(LOWER_MAX_BASES + LOWER_MAX_FIELDS) * 16u];
                    size_t pairs_bytes = 0u;
                    {
                        /* the inherit pairs: N x (Face id, Impl id) */
                        for (unsigned bi = 0u; bi < nbases; ++bi) {
                            pymergetic_rxf_intrinsic_core_word_write(
                                pairs + pairs_bytes, 8u, base_faces[bi]
                            );
                            pairs_bytes += 8u;
                            pymergetic_rxf_intrinsic_core_word_write(
                                pairs + pairs_bytes, 8u, base_impls[bi]
                            );
                            pairs_bytes += 8u;
                        }
                        /* the field pairs after the last word */
                        uint64_t run = 0u;
                        for (unsigned f = 0u; f < nf; ++f) {
                            pymergetic_rxf_intrinsic_core_word_write(
                                pairs + pairs_bytes, 8u, field_ids[f]
                            );
                            pairs_bytes += 8u;
                            pymergetic_rxf_intrinsic_core_word_write(
                                pairs + pairs_bytes, 8u, run
                            );
                            pairs_bytes += 8u;
                            run += widths[f];
                        }
                    }
                    spec.pairs = pairs;
                    spec.pairs_bytes = pairs_bytes;
                    unsigned w = 0u;
                    spec.words[w].caps_k = 2u;
                    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
                    spec.words[w].value = impl_id;
                    ++w;
                    /* ROUND CH — the circle words (threaded by obj_lay's pass) */
                    spec.words[w].caps_k = 2u;
                    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
                    spec.words[w].value = 0u;
                    ++w;
                    spec.words[w].caps_k = 2u;
                    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
                    spec.words[w].value = 0u;
                    ++w;
                    spec.words[w].caps_k = 3u;
                    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
                    spec.words[w].value = face_id;
                    ++w;
                    spec.words[w].caps_k = 3u;
                    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
                    spec.words[w].value = 0u;
                    ++w;
                    spec.words[w].caps_k = 3u;
                    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT;
                    spec.words[w].value = 0u;
                    ++w;
                    spec.words[w].caps_k = 3u;
                    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT;
                    spec.words[w].value = nbases; /* ROUND IN — the inheritance axis */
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
                    spec.words[w].value = offset;
                    ++w;
                    spec.words[w].caps_k = 5u;
                    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT;
                    spec.words[w].value = nf;
                    ++w;
                    spec.nwords = w;
                    /* the type.face prefix names the class catalog
                     * Face (what an object IS) */
                    spec.len.face_is_set = 1u;
                    spec.len.type_face = class_type_face;
                    if (obj_lay(&b, &spec, &impl_off2) != 0) {
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                        out->nobjects = 0u;
                        return 0;
                    }
                }
                mc.struct_face = face_id;
                mc.struct_impl = impl_id;
                out->struct_face_id = face_id;
                out->struct_impl_id = impl_id;
                /* round 17 — the class node records its Impl id:
                 * the method defs (children of this node) read it
                 * to hang their Faces under the class Impl */
                n->value2 = impl_id;
                /* ROUND IN — THE REVERSE INCREMENTS (the
                 * transaction's own pass): every base Impl's
                 * inherit.reverse.count rises by one IN THE SAME
                 * LAY — the class Impl already stands, the pairs
                 * already name it. THE TRANSACTION LAW: a base
                 * without the reverse word (a malformed or
                 * foreign object) refuses the whole lowering —
                 * but never half: the increments already written
                 * walk BACK (the undo), so the band the refuse
                 * leaves carries no half inheritance. */
                for (unsigned bi = 0u; bi < nbases; ++bi) {
                    size_t boff = 0u;
                    if (pymergetic_rxf_intrinsic_index_lookup(
                            band, band_len, base_impls[bi], &boff
                        )
                        != 0) {
                        inherit_undo(band, band_len, base_impls, bi);
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                        out->nobjects = 0u;
                        return 0;
                    }
                    uint64_t rv = 0u;
                    if (pymergetic_rxf_intrinsic_core_word_get(
                            pymergetic_rxf_intrinsic_core_ptr_add(band, boff), 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, &rv
                        )
                        != 0) {
                        inherit_undo(band, band_len, base_impls, bi);
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                        out->nobjects = 0u;
                        return 0; /* no reverse word: a foreign base refuses */
                    }
                    if (pymergetic_rxf_intrinsic_core_word_set(
                            band + boff, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, rv + 1u
                        )
                        != 0) {
                        return -1;
                    }
                }
            }
            /* the field objects + the class frame's defaults: one
             * pass, in field order — the field object carries
             * offset/ref/marker; the default word lays as the
             * CLASS FRAME object under the Impl (named
             * `default.<field>` — the constructor-as-make law
             * reads it at the call) */
            bag_t ibag;
            ibag.head = 0u;
            ibag.count = 0u;
            {
                unsigned fi = 0u;
                uint64_t run = 0u;
                for (uint16_t f = n->body_start;
                     f != LOWER_NONE && f < n->body_end && f < p.nnodes; ++f) {
                    if (p.nodes[f].parent != i || p.nodes[f].kind != NODE_FIELD) {
                        continue;
                    }
                    node_t *fn = &p.nodes[f];
                    uint64_t tface = type_face_resolve(&b, &p, &mc, fn->type, out);
                    if (tface == 0u) {
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                        out->nobjects = 0u;
                        return 0;
                    }
                    /* the field object */
                    {
                        pymergetic_rxf_intrinsic_core_make_word_t extra[4];
                        unsigned ne = 0u;
                        extra[ne].caps_k = 5u;
                        extra[ne].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_OFFSET;
                        extra[ne].value = run;
                        ++ne;
                        extra[ne].caps_k = 5u;
                        extra[ne].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE;
                        extra[ne].value = tface;
                        ++ne;
                        extra[ne].caps_k = 5u;
                        extra[ne].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL;
                        extra[ne].value = 0u;
                        ++ne;
                        extra[ne].caps_k = 5u;
                        extra[ne].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_MARKER;
                        extra[ne].value = fn->cond_op;
                        ++ne;
                        uint64_t fid2 = 0u;
                        size_t foff2 = 0u;
                        if (child_lay(
                                &b, impl_off2, impl_id, &ibag, field_ids[fi],
                                p.names[fn->name], 0u, 0, 0u, extra, ne, &fid2, &foff2
                            )
                            != 0) {
                            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                            out->nobjects = 0u;
                            return 0;
                        }
                        /* the ref.impl: the type Face's current
                         * Impl — when the Face is a PRE-MINTED
                         * nested class id (the Face lays below,
                         * in the nested class build), the pin
                         * stays 0 now and the NESTED build patches
                         * every referencing field after its Impl
                         * exists (the honest order: the field
                         * carries the Face, the Impl pins when
                         * the Face has one) */
                        {
                            size_t tf_off = 0u;
                            if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, tface, &tf_off)
                                == 0) {
                                pymergetic_rxf_intrinsic_core_layout_t tflay;
                                if (pymergetic_rxf_intrinsic_core_layout_read(
                                        pymergetic_rxf_intrinsic_core_ptr_add(band, tf_off),
                                        &tflay
                                    )
                                    == 0) {
                                    size_t place = 0u;
                                    if (pymergetic_rxf_intrinsic_core_word_place(
                                            &tflay, 4u,
                                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                            &place
                                        )
                                        == 0) {
                                        uint64_t timpl =
                                            pymergetic_rxf_intrinsic_core_word_read(
                                                pymergetic_rxf_intrinsic_core_ptr_add(
                                                    band, tf_off + place
                                                ),
                                                8u
                                            );
                                        if (pymergetic_rxf_intrinsic_core_word_set(
                                                band + foff2, 5u,
                                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL,
                                                timpl
                                            )
                                            != 0) {
                                            return -1;
                                        }
                                    }
                                }
                            }
                            /* the Face not laid yet: ref.impl rides
                             * 0 — the nested build's patch pass
                             * writes it below */
                        }
                    }
                    /* the DEFAULT: the class frame object — the
                     * constructor-as-make law's data. THE NONE
                     * LAW: a `none` default (the rhs spelling)
                     * carries the NONE VALUE OBJECT's word —
                     * the auto-laid `none` module child (the
                     * empty Option the genesis ships): the
                     * print door compares the default word with
                     * the none object's word and spells `=
                     * none`; a NUMBER default carries the
                     * literal. A NAME default resolves to the
                     * module object's word at the CONSTRUCTOR
                     * CALL, not here. */
                    {
                        char dname[LOWER_MAX_NAME + 8];
                        unsigned at = 0u;
                        const char *prefix = "default.";
                        for (size_t c = 0u; prefix[c] != '\0'; ++c) {
                            dname[at++] = prefix[c];
                        }
                        const char *fnm = p.names[fn->name];
                        for (size_t c = 0u; fnm[c] != '\0' && at + 1u < sizeof(dname); ++c) {
                            dname[at++] = fnm[c];
                        }
                        dname[at] = '\0';
                        uint64_t word = fn->value;
                        if (fn->rhs != LOWER_NONE
                            && c_streq(p.names[fn->rhs], (const uint8_t *)"none", 4u) == 1) {
                            /* the none default: the none VALUE
                             * OBJECT's word (the marker) */
                            uint64_t none_obj =
                                refuse_word_lay(&mc, name_add(&p, (const uint8_t *)"none", 4u));
                            if (none_obj != 0u) {
                                uint64_t none_word = 0u;
                                size_t noff = 0u;
                                if (pymergetic_rxf_intrinsic_index_lookup(
                                        band, band_len, none_obj, &noff
                                    )
                                    == 0) {
                                    pymergetic_rxf_intrinsic_core_layout_t nlay3;
                                    if (pymergetic_rxf_intrinsic_core_layout_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                band, noff
                                            ),
                                            &nlay3
                                        )
                                        == 0
                                        && nlay3.payload_bytes >= 8u) {
                                        none_word = pymergetic_rxf_intrinsic_core_word_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                band, noff + nlay3.payload_off
                                            ),
                                            8u
                                        );
                                        word = none_word;
                                    }
                                }
                            }
                        }
                        uint64_t did = 0u;
                        size_t doff = 0u;
                        if (child_lay(
                                &b, impl_off2, impl_id, &ibag, 0u, dname, 0u,
                                (const uint8_t *)&word, 8u, 0, 0u, &did, &doff
                            )
                            != 0) {
                            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                            out->nobjects = 0u;
                            return 0;
                        }
                    }
                    run += widths[fi];
                    ++fi;
                }
                /* the doc child under the Impl */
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
                                &b, impl_off2, impl_id, &ibag, 0u, "doc", 0u,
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
            }
            /* the NESTED classes: their nodes hang under this
             * class node — lay their Faces under the Impl (the
             * tree law: a nested definition is a node). The
             * nested build is the same shape one level down; the
             * nested class's Impl hangs under the OUTER class's
             * Impl. */
            for (uint16_t c2 = n->body_start;
                 c2 != LOWER_NONE && c2 < n->body_end && c2 < p.nnodes; ++c2) {
                if (p.nodes[c2].parent != i || p.nodes[c2].kind != NODE_CLASS) {
                    continue;
                }
                /* the nested class: its own Face under the OUTER
                 * Impl; the field/method walk is the same code —
                 * reuse through recursion is not the C law here,
                 * the nested build inlines the same family */
                {
                    uint64_t nface = 0u;
                    uint64_t nimpl = 0u;
                    /* the PRE-MINTED Face id (the outer fields
                     * resolved through it already — strip the
                     * mark); the Impl mints fresh */
                    if ((p.nodes[c2].value2 & PRE_MINT_MARK) != 0u) {
                        nface = p.nodes[c2].value2 & ~PRE_MINT_MARK;
                        p.nodes[c2].value2 = 0u; /* the Impl id rides below */
                    } else {
                        if (id_mint(&b, &nface) != 0) {
                            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                            out->nobjects = 0u;
                            return 0;
                        }
                    }
                    if (id_mint(&b, &nimpl) != 0) {
                        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                        out->nobjects = 0u;
                        return 0;
                    }
                    /* ROUND IN — the NESTED bases (the same
                     * resolution law): resolve before any lay,
                     * the same refuse family */
                    uint64_t nbase_faces[LOWER_MAX_BASES];
                    uint64_t nbase_impls[LOWER_MAX_BASES];
                    unsigned nnbases = 0u;
                    if (p.nodes[c2].text_at != LOWER_NONE && p.nodes[c2].text_len != 0u) {
                        nnbases = p.nodes[c2].text_len;
                        if (nnbases > LOWER_MAX_BASES) {
                            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                            out->nobjects = 0u;
                            return 0;
                        }
                        for (unsigned bi = 0u; bi < nnbases; ++bi) {
                            uint16_t bname =
                                (uint16_t)((uint8_t)p.texts[p.nodes[c2].text_at + bi * 2u]
                                            | ((uint16_t)(uint8_t)p.texts
                                                       [p.nodes[c2].text_at + bi * 2u + 1u]
                                               << 8));
                            uint64_t bface = type_face_resolve(&b, &p, &mc, bname, out);
                            if (bface == 0u || bface == nface) {
                                out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                                out->nobjects = 0u;
                                return 0;
                            }
                            uint64_t bimpl = 0u;
                            {
                                size_t bf_off = 0u;
                                if (pymergetic_rxf_intrinsic_index_lookup(
                                        band, band_len, bface, &bf_off
                                    )
                                    != 0) {
                                    out->refuse =
                                        PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                                    out->nobjects = 0u;
                                    return 0;
                                }
                                pymergetic_rxf_intrinsic_core_layout_t bflay;
                                if (pymergetic_rxf_intrinsic_core_layout_read(
                                        pymergetic_rxf_intrinsic_core_ptr_add(band, bf_off),
                                        &bflay
                                    )
                                    != 0) {
                                    out->refuse =
                                        PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                                    out->nobjects = 0u;
                                    return 0;
                                }
                                uint8_t bc4 =
                                    pymergetic_rxf_intrinsic_core_caps_get(&bflay.header, 4u);
                                if ((bc4
                                     & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT)
                                    == 0u) {
                                    out->refuse =
                                        PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                                    out->nobjects = 0u;
                                    return 0;
                                }
                                size_t bplace = 0u;
                                if (pymergetic_rxf_intrinsic_core_word_place(
                                        &bflay, 4u,
                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                        &bplace
                                    )
                                    != 0) {
                                    out->refuse =
                                        PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                                    out->nobjects = 0u;
                                    return 0;
                                }
                                bimpl = pymergetic_rxf_intrinsic_core_word_read(
                                    pymergetic_rxf_intrinsic_core_ptr_add(band, bf_off + bplace),
                                    8u
                                );
                                if (bimpl == 0u || bimpl == nimpl) {
                                    out->refuse =
                                        PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                                    out->nobjects = 0u;
                                    return 0;
                                }
                            }
                            nbase_faces[bi] = bface;
                            nbase_impls[bi] = bimpl;
                        }
                    }
                    /* the nested Face's name: the lowercase
                     * spelling, a child of the OUTER Impl */
                    {
                        char lname[LOWER_MAX_NAME];
                        camel_lower(p.names[p.nodes[c2].name], lname, sizeof(lname));
                        pymergetic_rxf_intrinsic_core_make_word_t extra[3];
                        extra[0].caps_k = 4u;
                        extra[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD;
                        extra[0].value = nimpl;
                        extra[1].caps_k = 4u;
                        extra[1].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT;
                        extra[1].value = 1u;
                        extra[2].caps_k = 4u;
                        extra[2].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT;
                        extra[2].value = nimpl;
                        uint64_t fid = 0u;
                        size_t foff = 0u;
                        if (child_lay(
                                &b, impl_off2, impl_id, &ibag, nface, lname, 0u, 0, 0u,
                                extra, 3u, &fid, &foff
                            )
                            != 0) {
                            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                            out->nobjects = 0u;
                            return 0;
                        }
                    }
                    /* the nested Impl: the fields of the nested
                     * class (the same width law), under the
                     * nested Face */
                    {
                        uint64_t nfield_ids[LOWER_MAX_FIELDS];
                        unsigned nnf = 0u;
                        uint64_t noffset = 0u;
                        uint64_t nwidths[LOWER_MAX_FIELDS];
                        for (uint16_t f = p.nodes[c2].body_start;
                             f != LOWER_NONE && f < p.nodes[c2].body_end && f < p.nnodes; ++f) {
                            if (p.nodes[f].parent != c2 || p.nodes[f].kind != NODE_FIELD) {
                                continue;
                            }
                            if (nnf >= LOWER_MAX_FIELDS) {
                                out->refuse =
                                    PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW;
                                out->nobjects = 0u;
                                return 0;
                            }
                            uint64_t tface =
                                type_face_resolve(&b, &p, &mc, p.nodes[f].type, out);
                            uint64_t width = 8u;
                            if (tface != 0u) {
                                size_t tf_off = 0u;
                                if (pymergetic_rxf_intrinsic_index_lookup(
                                        band, band_len, tface, &tf_off
                                    )
                                    == 0) {
                                    pymergetic_rxf_intrinsic_core_layout_t tflay;
                                    if (pymergetic_rxf_intrinsic_core_layout_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(band, tf_off),
                                            &tflay
                                        )
                                        == 0) {
                                        uint8_t tc4 = pymergetic_rxf_intrinsic_core_caps_get(
                                            &tflay.header, 4u
                                        );
                                        if ((tc4
                                             & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT)
                                            != 0u) {
                                            size_t place = 0u;
                                            if (pymergetic_rxf_intrinsic_core_word_place(
                                                    &tflay, 4u,
                                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                                    &place
                                                )
                                                == 0) {
                                                uint64_t timpl =
                                                    pymergetic_rxf_intrinsic_core_word_read(
                                                        pymergetic_rxf_intrinsic_core_ptr_add(
                                                            band, tf_off + place
                                                        ),
                                                        8u
                                                    );
                                                size_t ti_off = 0u;
                                                if (pymergetic_rxf_intrinsic_index_lookup(
                                                        band, band_len, timpl, &ti_off
                                                    )
                                                    == 0) {
                                                    pymergetic_rxf_intrinsic_core_layout_t
                                                        tilay;
                                                    if (pymergetic_rxf_intrinsic_core_layout_read(
                                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                                band, ti_off
                                                            ),
                                                            &tilay
                                                        )
                                                        == 0) {
                                                        uint8_t tc5 =
                                                            pymergetic_rxf_intrinsic_core_caps_get(
                                                                &tilay.header, 5u
                                                            );
                                                        if ((tc5
                                                             & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH)
                                                                != 0u
                                                            && pymergetic_rxf_intrinsic_core_word_place(
                                                                   &tilay, 5u,
                                                                   PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH,
                                                                   &place
                                                               )
                                                                == 0) {
                                                            uint64_t wv =
                                                                pymergetic_rxf_intrinsic_core_word_read(
                                                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                                                        band, ti_off + place
                                                                    ),
                                                                    8u
                                                                );
                                                            if (wv != 0u && wv <= 8u) {
                                                                width = wv;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            nwidths[nnf] = width;
                            if (id_mint(&b, &nfield_ids[nnf]) != 0) {
                                out->refuse =
                                    PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                                out->nobjects = 0u;
                                return 0;
                            }
                            noffset += width;
                            ++nnf;
                        }
                        size_t nimpl_off = 0u;
                        {
                            pymergetic_rxf_intrinsic_core_make_t spec;
                            len_empty(&spec.len);
                            /* ROUND IN — the inherit pairs ride
                             * FIRST (bit-map.md's order), the
                             * field pairs behind them */
                            uint8_t pairs[(LOWER_MAX_BASES + LOWER_MAX_FIELDS) * 16u];
                            size_t pairs_bytes = 0u;
                            {
                                for (unsigned bi = 0u; bi < nnbases; ++bi) {
                                    pymergetic_rxf_intrinsic_core_word_write(
                                        pairs + pairs_bytes, 8u, nbase_faces[bi]
                                    );
                                    pairs_bytes += 8u;
                                    pymergetic_rxf_intrinsic_core_word_write(
                                        pairs + pairs_bytes, 8u, nbase_impls[bi]
                                    );
                                    pairs_bytes += 8u;
                                }
                                uint64_t run2 = 0u;
                                for (unsigned f = 0u; f < nnf; ++f) {
                                    pymergetic_rxf_intrinsic_core_word_write(
                                        pairs + pairs_bytes, 8u, nfield_ids[f]
                                    );
                                    pairs_bytes += 8u;
                                    pymergetic_rxf_intrinsic_core_word_write(
                                        pairs + pairs_bytes, 8u, run2
                                    );
                                    pairs_bytes += 8u;
                                    run2 += nwidths[f];
                                }
                            }
                            spec.pairs = pairs;
                            spec.pairs_bytes = pairs_bytes;
                            unsigned w = 0u;
                            spec.words[w].caps_k = 2u;
                            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
                            spec.words[w].value = nimpl;
                            ++w;
                            /* ROUND CH — the circle words (threaded by obj_lay's pass) */
                            spec.words[w].caps_k = 2u;
                            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
                            spec.words[w].value = 0u;
                            ++w;
                            spec.words[w].caps_k = 2u;
                            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
                            spec.words[w].value = 0u;
                            ++w;
                            spec.words[w].caps_k = 3u;
                            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
                            spec.words[w].value = nface;
                            ++w;
                            spec.words[w].caps_k = 3u;
                            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
                            spec.words[w].value = 0u;
                            ++w;
                            spec.words[w].caps_k = 3u;
                            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT;
                            spec.words[w].value = 0u;
                            ++w;
                            spec.words[w].caps_k = 3u;
                            spec.words[w].bit =
                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT;
                            spec.words[w].value = nnbases; /* ROUND IN — the nested bases */
                            ++w;
                            spec.words[w].caps_k = 3u;
                            spec.words[w].bit =
                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT;
                            spec.words[w].value = 0u;
                            ++w;
                            spec.words[w].caps_k = 4u;
                            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV;
                            spec.words[w].value = nimpl;
                            ++w;
                            spec.words[w].caps_k = 4u;
                            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT;
                            spec.words[w].value = nimpl;
                            ++w;
                            spec.words[w].caps_k = 4u;
                            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND;
                            spec.words[w].value = nface;
                            ++w;
                            spec.words[w].caps_k = 5u;
                            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH;
                            spec.words[w].value = noffset;
                            ++w;
                            spec.words[w].caps_k = 5u;
                            spec.words[w].bit =
                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT;
                            spec.words[w].value = nnf;
                            ++w;
                            spec.nwords = w;
                            /* the nested class Impl carries the class
                             * catalog pin too (what an object IS —
                             * the print door reads it for the
                             * `class` spelling) */
                            {
                                size_t ctf_off2 = 0u;
                                if (pymergetic_rxf_intrinsic_core_find(
                                        band, band_len,
                                        (const uint8_t *)"pymergetic.rxf.types.class",
                                        c_strlen("pymergetic.rxf.types.class"), &ctf_off2
                                    )
                                    == 0) {
                                    pymergetic_rxf_intrinsic_core_layout_t clay2;
                                    if (pymergetic_rxf_intrinsic_core_layout_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                band, ctf_off2
                                            ),
                                            &clay2
                                        )
                                        == 0) {
                                        size_t place2 = 0u;
                                        if (pymergetic_rxf_intrinsic_core_word_place(
                                                &clay2, 2u,
                                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME,
                                                &place2
                                            )
                                            == 0) {
                                            spec.len.face_is_set = 1u;
                                            spec.len.type_face =
                                                pymergetic_rxf_intrinsic_core_word_read(
                                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                                        band, ctf_off2 + place2
                                                    ),
                                                    8u
                                                );
                                        }
                                    }
                                }
                            }
                            if (obj_lay(&b, &spec, &nimpl_off) != 0) {
                                out->refuse =
                                    PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                                out->nobjects = 0u;
                                return 0;
                            }
                            /* ROUND IN — the NESTED reverse
                             * increments (the same transaction
                             * law: undo on a malformed base) */
                            for (unsigned bi = 0u; bi < nnbases; ++bi) {
                                size_t boff = 0u;
                                if (pymergetic_rxf_intrinsic_index_lookup(
                                        band, band_len, nbase_impls[bi], &boff
                                    )
                                    != 0) {
                                    inherit_undo(band, band_len, nbase_impls, bi);
                                    out->refuse =
                                        PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                                    out->nobjects = 0u;
                                    return 0;
                                }
                                uint64_t rv = 0u;
                                if (pymergetic_rxf_intrinsic_core_word_get(
                                        pymergetic_rxf_intrinsic_core_ptr_add(band, boff), 3u,
                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT,
                                        &rv
                                    )
                                    != 0) {
                                    inherit_undo(band, band_len, nbase_impls, bi);
                                    out->refuse =
                                        PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                                    out->nobjects = 0u;
                                    return 0;
                                }
                                if (pymergetic_rxf_intrinsic_core_word_set(
                                        band + boff, 3u,
                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT,
                                        rv + 1u
                                    )
                                    != 0) {
                                    return -1;
                                }
                            }
                        }
                        /* the nested fields */
                        {
                            bag_t nibag;
                            nibag.head = 0u;
                            nibag.count = 0u;
                            unsigned fi2 = 0u;
                            uint64_t run2 = 0u;
                            for (uint16_t f = p.nodes[c2].body_start;
                                 f != LOWER_NONE && f < p.nodes[c2].body_end && f < p.nnodes;
                                 ++f) {
                                if (p.nodes[f].parent != c2 || p.nodes[f].kind != NODE_FIELD) {
                                    continue;
                                }
                                uint64_t tface =
                                    type_face_resolve(&b, &p, &mc, p.nodes[f].type, out);
                                if (tface == 0u) {
                                    out->refuse =
                                        PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE;
                                    out->nobjects = 0u;
                                    return 0;
                                }
                                pymergetic_rxf_intrinsic_core_make_word_t extra[4];
                                unsigned ne = 0u;
                                extra[ne].caps_k = 5u;
                                extra[ne].bit =
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_OFFSET;
                                extra[ne].value = run2;
                                ++ne;
                                extra[ne].caps_k = 5u;
                                extra[ne].bit =
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE;
                                extra[ne].value = tface;
                                ++ne;
                                extra[ne].caps_k = 5u;
                                extra[ne].bit =
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL;
                                extra[ne].value = 0u;
                                ++ne;
                                extra[ne].caps_k = 5u;
                                extra[ne].bit =
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_MARKER;
                                extra[ne].value = p.nodes[f].cond_op;
                                ++ne;
                                uint64_t fid2 = 0u;
                                size_t foff2 = 0u;
                                if (child_lay(
                                        &b, nimpl_off, nimpl, &nibag, nfield_ids[fi2],
                                        p.names[p.nodes[f].name], 0u, 0, 0u, extra, ne, &fid2,
                                        &foff2
                                    )
                                    != 0) {
                                    out->refuse =
                                        PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM;
                                    out->nobjects = 0u;
                                    return 0;
                                }
                                {
                                    size_t tf_off = 0u;
                                    if (pymergetic_rxf_intrinsic_index_lookup(
                                            band, band_len, tface, &tf_off
                                        )
                                        != 0) {
                                        return -1;
                                    }
                                    pymergetic_rxf_intrinsic_core_layout_t tflay;
                                    if (pymergetic_rxf_intrinsic_core_layout_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(band, tf_off),
                                            &tflay
                                        )
                                        != 0) {
                                        return -1;
                                    }
                                    size_t place = 0u;
                                    if (pymergetic_rxf_intrinsic_core_word_place(
                                            &tflay, 4u,
                                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                            &place
                                        )
                                        != 0) {
                                        return -1;
                                    }
                                    uint64_t timpl =
                                        pymergetic_rxf_intrinsic_core_word_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                band, tf_off + place
                                            ),
                                            8u
                                        );
                                    if (pymergetic_rxf_intrinsic_core_word_set(
                                            band + foff2, 5u,
                                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL,
                                            timpl
                                        )
                                        != 0) {
                                        return -1;
                                    }
                                }
                                run2 += nwidths[fi2];
                                ++fi2;
                            }
                            /* publish the nested fields into the
                             * registry (round 17's law: the method
                             * bodies find EVERY class's fields by
                             * name — the outer and the nested
                             * tables alike) */
                            {
                                fieldref_t *nfrefs = mc.class_fields[mc.nclass_tables];
                                unsigned npublished = 0u;
                                for (uint16_t f = p.nodes[c2].body_start;
                                     f != LOWER_NONE && f < p.nodes[c2].body_end
                                     && f < p.nnodes;
                                     ++f) {
                                    if (p.nodes[f].parent != c2 || p.nodes[f].kind != NODE_FIELD) {
                                        continue;
                                    }
                                    if (npublished >= LOWER_MAX_FIELDS
                                        || mc.nclass_tables >= 8u) {
                                        break;
                                    }
                                    nfrefs[npublished].name = p.nodes[f].name;
                                    nfrefs[npublished].field_obj = nfield_ids[npublished];
                                    nfrefs[npublished].type_face = 0u;
                                    nfrefs[npublished].width =
                                        (nwidths[npublished] <= 8u)
                                            ? (uint8_t)nwidths[npublished]
                                            : 8u;
                                    nfrefs[npublished].offset = 0u; /* filled below */
                                    ++npublished;
                                }
                                /* the offsets: run2 order */
                                {
                                    uint64_t run3 = 0u;
                                    unsigned pi = 0u;
                                    for (uint16_t f = p.nodes[c2].body_start;
                                         f != LOWER_NONE && f < p.nodes[c2].body_end
                                         && f < p.nnodes;
                                         ++f) {
                                        if (p.nodes[f].parent != c2
                                            || p.nodes[f].kind != NODE_FIELD) {
                                            continue;
                                        }
                                        if (pi >= npublished) {
                                            break;
                                        }
                                        nfrefs[pi].offset = run3;
                                        run3 += nwidths[pi];
                                        ++pi;
                                    }
                                }
                                mc.field_tables[mc.nfield_tables] = nfrefs;
                                mc.field_table_n[mc.nfield_tables] = npublished;
                                ++mc.nfield_tables;
                                ++mc.nclass_tables;
                            }
                            /* the nested class's doc child */
                            {
                                uint16_t doc_node = LOWER_NONE;
                                for (uint16_t j = (uint16_t)(c2 + 1u); j < p.nnodes; ++j) {
                                    if (p.nodes[j].kind == NODE_DOC
                                        && p.nodes[j].parent == c2) {
                                        doc_node = j;
                                        break;
                                    }
                                }
                                if (doc_node != LOWER_NONE) {
                                    uint64_t did = 0u;
                                    size_t doff = 0u;
                                    if (child_lay(
                                            &b, nimpl_off, nimpl, &nibag, 0u, "doc", 0u,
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
                        /* register the nested class by its name —
                         * a field typed to it resolves (the
                         * module-level name table: Stats's field
                         * hangs under echo's Impl; the resolver
                         * walks the module's bag — the nested
                         * class's Face needs a module-bag route:
                         * the name table carries it) */
                        if (p.nodes[c2].name < LOWER_MAX_SYMBOLS) {
                            mc.class_face[p.nodes[c2].name] = nface;
                            mc.has_class[p.nodes[c2].name] = 1;
                        }
                        /* the nested class node records its Impl id
                         * (the method hang reads it, the same law
                         * as the outer class) */
                        p.nodes[c2].value2 = nimpl;
                        /* THE REF.IMPL PATCH: every outer field
                         * whose ref.face names the nested Face
                         * pins the Impl now (the field laid before
                         * the Face existed — the pin rides 0;
                         * this pass walks the outer Impl's bag) */
                        {
                            uint64_t pfcur = 0u;
                            uint64_t pfcount = 0u;
                            if (pymergetic_rxf_intrinsic_core_word_get(
                                    pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off2), 3u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &pfcur
                                )
                                == 0) {
                                pymergetic_rxf_intrinsic_core_word_get(
                                    pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off2), 3u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &pfcount
                                );
                                for (uint64_t pw = 0u; pw < pfcount && pfcur != 0u; ++pw) {
                                    size_t pf_off = 0u;
                                    if (pymergetic_rxf_intrinsic_index_lookup(
                                            band, band_len, pfcur, &pf_off
                                        )
                                        != 0) {
                                        break;
                                    }
                                    pymergetic_rxf_intrinsic_core_layout_t pflay;
                                    if (pymergetic_rxf_intrinsic_core_layout_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                band, pf_off
                                            ),
                                            &pflay
                                        )
                                        != 0) {
                                        break;
                                    }
                                    uint8_t pc5 = pymergetic_rxf_intrinsic_core_caps_get(
                                        &pflay.header, 5u
                                    );
                                    if ((pc5
                                         & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE)
                                        != 0u) {
                                        size_t pplace = 0u;
                                        if (pymergetic_rxf_intrinsic_core_word_place(
                                                &pflay, 5u,
                                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE,
                                                &pplace
                                            )
                                            == 0) {
                                            uint64_t rf = pymergetic_rxf_intrinsic_core_word_read(
                                                pymergetic_rxf_intrinsic_core_ptr_add(
                                                    band, pf_off + pplace
                                                ),
                                                8u
                                            );
                                            if (rf == nface) {
                                                pymergetic_rxf_intrinsic_core_word_set(
                                                    band + pf_off, 5u,
                                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL,
                                                    nimpl
                                                );
                                            }
                                        }
                                    }
                                    if (pymergetic_rxf_intrinsic_core_word_get(
                                            pymergetic_rxf_intrinsic_core_ptr_add(band, pf_off),
                                            3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT,
                                            &pfcur
                                        )
                                        != 0) {
                                        break;
                                    }
                                }
                            }
                        }
                        /* the nested class's METHODS: def nodes
                         * under the nested class node — the
                         * method build below walks them through
                         * the shared helper */
                    }
                }
            }
            /* the METHODS: def nodes under this class node (and
             * under the nested class nodes) — the def build with
             * the Face under the CLASS'S Impl (not the module's
             * bag). The methods' `self` param types to the class
             * Face through the module's class table. */
            {
                /* the class Impl's bag ring — the methods splice
                 * under it */
                size_t cimpl_off = 0u;
                if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &cimpl_off)
                    != 0) {
                    return -1;
                }
                (void)cimpl_off;
            }
            /* method defs: NODE_DEF children of this class node
             * — handled by the shared walk below (the def node
             * check reads the PARENT kind); the PASS 1 loop walks
             * them in order: a def whose parent is a class lays
             * under the class Impl. The def_lower call site is
             * the case NODE_DEF below — it needs the class
             * context; the walk hands it through mc. */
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
