/* pymergetic.rxf.intrinsic.compiler.parse — the unit.
 *
 * The header is the ABI (parse.h); this unit includes it, the
 * package face and the lex door (a door calls its neighbour
 * through its header — the header law of code.md).
 */
#include "pymergetic/rxf/intrinsic/compiler/parse.h"

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/lex.h"

/* the parser state: the cursor and the lookahead token */
typedef struct {
    pymergetic_rxf_intrinsic_compiler_lex_t lex;
    pymergetic_rxf_intrinsic_compiler_token_t tok; /* the lookahead */
    int err;
} parser_t;

static void next(parser_t *p) {
    if (p->err == 0) {
        if (pymergetic_rxf_intrinsic_compiler_lex(&p->lex, &p->tok) != 0) {
            p->err = -1;
        }
    }
}

/* does the lookahead spell the byte? */
static int at_punct(parser_t *p, char c) {
    return p->err == 0 && p->tok.kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT
           && p->tok.len == 1u && p->tok.text[0] == c;
}

/* does the lookahead spell the keyword? (the kind + length say
 * it; the spelling check rides the caller's first-letter test) */
static int at_keyword(parser_t *p, size_t n) {
    return p->err == 0 && p->tok.kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD
           && p->tok.len == n;
}

static int is_return(parser_t *p) {
    return at_keyword(p, 6u) && p->tok.text[0] == 'r';
}

/* does the lookahead spell the identifier? (answers the index) */
static int param_index(const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                       const pymergetic_rxf_intrinsic_compiler_token_t *tok) {
    for (unsigned i = 0; i < fn->nparams; ++i) {
        const char *a = fn->params[i];
        const char *b = tok->text;
        unsigned j = 0u;
        while (j < tok->len && a[j] == b[j]) {
            ++j;
        }
        if (j == tok->len && a[j] == '\0') {
            return (int)i;
        }
    }
    return -1;
}

/* the tree builder: appends a node, answers its index */
static int add_node(pymergetic_rxf_intrinsic_compiler_function_t *fn, uint8_t kind, uint8_t param,
                    uint64_t number, uint16_t left, uint16_t right) {
    if (fn->nnodes >= PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_NODES) {
        return -1; /* the tree does not fit: refused */
    }
    fn->nodes[fn->nnodes].kind = kind;
    fn->nodes[fn->nnodes].param = param;
    fn->nodes[fn->nnodes].number = number;
    fn->nodes[fn->nnodes].left = left;
    fn->nodes[fn->nnodes].right = right;
    ++fn->nnodes;
    return (int)(fn->nnodes - 1u);
}

/* the expression grammar (precedence climbing):
 *   expr    := term (('+'|'-') term)*
 *   term    := factor ('*' factor)*
 *   factor  := NUMBER | IDENT | '(' expr ')'
 */
static int parse_expr(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn);

static int parse_factor(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn) {
    if (p->err != 0) {
        return -1;
    }
    if (p->tok.kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_NUMBER) {
        uint64_t v = p->tok.value;
        next(p);
        return add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NUMBER, 0u, v,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE);
    }
    if (p->tok.kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT) {
        int idx = param_index(fn, &p->tok);
        if (idx < 0) {
            return -1; /* an unknown name: refused */
        }
        next(p);
        return add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM, (uint8_t)idx, 0u,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE);
    }
    if (at_punct(p, '(')) {
        next(p);
        /* a parenthesized expression is the full expression
         * grammar inside (the grouping the parens name) */
        int inner = parse_expr(p, fn);
        if (inner < 0) {
            return -1;
        }
        if (!at_punct(p, ')')) {
            return -1;
        }
        next(p);
        return inner;
    }
    return -1;
}

static int parse_term(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn) {
    int left = parse_factor(p, fn);
    if (left < 0) {
        return -1;
    }
    while (at_punct(p, '*')) {
        next(p);
        int right = parse_factor(p, fn);
        if (right < 0) {
            return -1;
        }
        left = add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MUL, 0u, 0u, (uint16_t)left,
                        (uint16_t)right);
        if (left < 0) {
            return -1;
        }
    }
    return left;
}

static int parse_expr(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn) {
    int left = parse_term(p, fn);
    if (left < 0) {
        return -1;
    }
    while (at_punct(p, '+') || at_punct(p, '-')) {
        uint8_t kind = at_punct(p, '+') ? (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADD
                                        : (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_SUB;
        next(p);
        int right = parse_term(p, fn);
        if (right < 0) {
            return -1;
        }
        left = add_node(fn, kind, 0u, 0u, (uint16_t)left, (uint16_t)right);
        if (left < 0) {
            return -1;
        }
    }
    return left;
}

int pymergetic_rxf_intrinsic_compiler_parse(
    const uint8_t *text, size_t text_len, pymergetic_rxf_intrinsic_compiler_function_t *out
) {
    parser_t p;
    p.lex.text = text;
    p.lex.text_len = text_len;
    p.lex.pos = 0u;
    p.err = 0;
    next(&p);

    /* uint64_t name(...) */
    if (!at_keyword(&p, 8u) || p.tok.text[0] != 'u') {
        return -1; /* not `uint64_t` */
    }
    next(&p);
    if (p.tok.kind != PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT) {
        return -1;
    }
    size_t n = p.tok.len;
    for (size_t i = 0; i < n; ++i) {
        out->name[i] = p.tok.text[i];
    }
    out->name[n] = '\0';
    next(&p);

    /* (uint64_t a, uint64_t b) */
    if (!at_punct(&p, '(')) {
        return -1;
    }
    next(&p);
    out->nparams = 0u;
    if (!at_punct(&p, ')')) {
        for (;;) {
            if (!at_keyword(&p, 8u) || p.tok.text[0] != 'u') {
                return -1; /* not `uint64_t` */
            }
            next(&p);
            if (p.tok.kind != PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT) {
                return -1;
            }
            if (out->nparams >= PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) {
                return -1;
            }
            size_t pn = p.tok.len;
            for (size_t i = 0; i < pn; ++i) {
                out->params[out->nparams][i] = p.tok.text[i];
            }
            out->params[out->nparams][pn] = '\0';
            ++out->nparams;
            next(&p);
            if (at_punct(&p, ',')) {
                next(&p);
                continue;
            }
            break;
        }
    }
    if (!at_punct(&p, ')')) {
        return -1;
    }
    next(&p);

    /* { return <expr>; } */
    if (!at_punct(&p, '{')) {
        return -1;
    }
    next(&p);
    if (!is_return(&p)) {
        return -1;
    }
    next(&p);
    out->nnodes = 0u;
    int root = parse_expr(&p, out);
    if (root < 0 || p.err != 0) {
        return -1;
    }
    if (!at_punct(&p, ';')) {
        return -1;
    }
    next(&p);
    if (!at_punct(&p, '}')) {
        return -1;
    }
    next(&p);
    if (p.tok.kind != PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_END) {
        return -1; /* more text than one function: refused (round 1) */
    }
    return 0;
}
