/* pymergetic.rxf.intrinsic.compiler.parse — the unit.
 *
 * The header is the ABI (parse.h); this unit includes it, the
 * package face and the lex door (a door calls its neighbour
 * through its header — the header law of code.md).
 *
 * The grammar of round 3 (round 7 widens the types; round 10
 * adds the struct shape of the door bodies):
 *
 *   function := TYPE IDENT '(' params ')' block
 *   params   := TYPE '*'? IDENT (',' TYPE '*'? IDENT)* | empty
 *
 * TYPE is any door type keyword (uint64_t, int, size_t, uint8_t,
 * uint16_t, uint32_t) — every door value is a u64 (code.md: a
 * pointer is a u64), the star of a pointer parameter is the
 * spelling, not a separate kind.
 *   block    := '{' stmt* '}'
 *   stmt     := TYPE '*'? IDENT ('=' expr)? ';'             (a declaration)
 *             | TYPENAME '*'? IDENT ('=' expr)? ';'         (round 10 — see below)
 *             | IDENT '=' expr ';'
 *             | IDENT '[' expr ']' '=' expr ';'             (a byte store; a WORD store through a pointer param — round BX)
 *             | expr ';'                                    (round 10: a bare call)
 *             | 'while' '(' expr ')' block
 *             | 'if' '(' expr ')' block ('else' ...)?
 *             | 'return' expr? ';'
 *   expr     := or
 *   or       := and ('||' and)*
 *   and      := bitand ('&&' bitand)*
 *   bitand   := cmp ('&' cmp)*                              (round BX: the value AND)
 *   cmp      := add (('=='|'!='|'<'|'>'|'<='|'>=') add)?   (non-associative)
 *   add      := term (('+'|'-') term)*
 *   term     := unary (('*'|'/'|'%') unary)*
 *   unary    := '!' unary | '-' unary | '&' IDENT ('.' IDENT)? | '*' IDENT | factor
 *   factor   := NUMBER
 *             | '(' TYPE ')' unary                         (round 10: a cast)
 *             | '(' expr ')'
 *             | IDENT ('[' expr ']')? | IDENT '(' args ')'? | IDENT '.' IDENT
 *
 * IDENT '(' args ')' is a CALL (code.md — the alias table): the
 * name is not a parameter or a local, so it names a callee; the
 * parser allots the callee a slot in the call table (the first
 * call allots slot 0, the next new name slot 1, ...) and the
 * CALL node carries the slot index and the argument count. The
 * binary holds only slot numbers — the Impl's code.alias.count
 * pairs name the targets.
 *
 * IDENT '[' expr ']' without a store is a byte load (an INDEX
 * node). Expressions are post-order nodes; statements point at
 * expression roots. Streaming law: the parser refuses what does
 * not fit.
 *
 * Round 10 — the struct shape, and the member-offset decision.
 *
 * The real door bodies hold struct VALUES of types the headers
 * define: `pymergetic_rxf_intrinsic_core_layout_t lay;` then
 * `lay.total_len`, and calls like layout_read(obj, &lay) that
 * fill the value through a member pointer. Three grammar pieces
 * follow:
 *
 *   1. TYPENAME declarations. The typedef name is an IDENT the
 *      compiler has no layout for (the compiler never reads
 *      headers — code.md: the include list is Impl metadata,
 *      the unit text names the doors). The declaration accepts
 *      the unknown type and allots the local a plain u64 slot:
 *      every door value is a u64 (code.md), and a struct VALUE
 *      is what the slot HOLDS, not what the slot IS — the
 *      emitter's frame law does not change. The size the C
 *      frame would give the struct is knowledge the compiler
 *      does not have; a u64 slot holding its FIRST word is the
 *      honest stand-in the tree records (the member node names
 *      the rest — see below).
 *
 *   2. Member reads: IDENT '.' IDENT — a MEMBER node (kind 22)
 *      naming the base slot (param) and the field's index in
 *      the function's member-name table (number). THE OFFSET
 *      DECISION: the unit text cannot say where a field sits —
 *      that is header knowledge — and code.md's Binary law
 *      ("the bytes hold nothing the band cannot check") forbids
 *      baking a guess into machine code. So the tree keeps the
 *      access SYMBOLIC and the emitter REFUSES the kind (the
 *      default case, -1): a unit that reads a member parses but
 *      does not yet compile. This is the deliberate cut of
 *      round 10 — the parse-count proof is the metric, the
 *      MEMBER tree is the shape a later layout-aware round
 *      wires (the offsets register beside the alias pairs on
 *      the Impl, the same pinning law as code.alias.count).
 *
 *   3. Door-type casts: '(TYPE) unary' — (uint64_t)x,
 *      (size_t)*out. A cast to a door type names no run-time
 *      kind (a pointer is a u64 — code.md); the node is the
 *      operand alone.
 *
 * Round 10 also carries the bare call statement `name(args);`
 * (STMT_EXPR — word_set.c's word_write call trusts the helper,
 * the answer drops), because a call whose answer is dropped is
 * exactly the statement shape the doors use for their writes.
 *
 * ROUND BX — THE BITWISE WORDS. The door bodies speak three
 * constructs the subset did not carry; the round grows them:
 *
 *   1. The value AND `a & b` — the BIT_AND node (kind 23). The
 *      C precedence law: bit-and sits BETWEEN cmp and && —
 *      `and := bitand ('&&' bitand)*`, `bitand := cmp ('&' cmp)*`.
 *      A single & inside parse_bitand is the VALUE AND; the
 *      address-of `&IDENT` stays in parse_unary (prefix
 *      position — never confused: the binary & only appears
 *      after a complete operand, the prefix & only before one).
 *   2. The address-of-member `&slot.field` — the ADDR_MEMBER
 *      node (kind 24): `caps_get(&reg.header, k)` hands a
 *      callee the struct member's ADDRESS. The member's byte
 *      offset is header knowledge the unit text does not carry
 *      (round 10's law), so the tree stays symbolic (the
 *      member-name table) and the registered offset resolves
 *      at emit time — the MEMBER node's own cut, applied to
 *      the address.
 *   3. The WORD STORE through a pointer param: `out_ids[i] = v`
 *      stores a full u64 when the base slot's declared POINTEE
 *      is a u64 kind (uint64_t/size_t/int behind the star — the
 *      param list records the answer at parse time, the
 *      param_is_ptr table on the function). A byte pointee
 *      (uint8_t and the fixed widths — field_set's `at[i] = v`)
 *      keeps the round-2 byte-store law; the emitter checks
 *      the table.
 */
#include "pymergetic/rxf/intrinsic/compiler/parse.h"

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/lex.h"
#include <stddef.h>
#include <stdint.h>

/* the parser state */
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

/* does the lookahead spell the two-byte operator? */
static int at_punct2(parser_t *p, char a, char b) {
    return p->err == 0 && p->tok.kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT
           && p->tok.len == 2u && p->tok.text[0] == a && p->tok.text[1] == b;
}

/* does the lookahead spell the keyword? */
static int at_kw(parser_t *p, const char *kw) {
    if (p->err != 0 || p->tok.kind != PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD) {
        return 0;
    }
    size_t i = 0u;
    while (i < p->tok.len && kw[i] != '\0' && p->tok.text[i] == kw[i]) {
        ++i;
    }
    return i == p->tok.len && kw[i] == '\0';
}

/* is the lookahead an identifier? (answers it in out when not NULL) */
static int at_ident(parser_t *p) {
    return p->err == 0 && p->tok.kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT;
}

/* is the lookahead a door type keyword? (round 7: every door
 * value is a u64 — int, size_t and the fixed widths name the
 * same slot kind) */
static int at_type(parser_t *p) {
    return at_kw(p, "uint64_t") || at_kw(p, "int") || at_kw(p, "size_t")
           || at_kw(p, "uint8_t") || at_kw(p, "uint16_t") || at_kw(p, "uint32_t");
}

/* skip a 'const' qualifier (round 8: the seat's image pointer
 * is const — the qualifier names no run-time kind, the door
 * value is a u64 either way). Call before at_type where a
 * qualified type may stand. */
static void skip_const(parser_t *p) {
    if (p->err == 0 && p->tok.kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT) {
        size_t i = 0u;
        const char *word = "const";
        while (i < p->tok.len && word[i] != '\0' && p->tok.text[i] == word[i]) {
            ++i;
        }
        if (i == p->tok.len && word[i] == '\0') {
            next(p);
        }
    }
}

/* the slot tables: a name is a parameter (0..5) or a local
 * (6..13); the answer is the slot index, -1 when unknown */
static int slot_of(const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                   const char *name, size_t name_len) {
    for (unsigned i = 0; i < fn->nparams; ++i) {
        size_t j = 0u;
        while (j < name_len && fn->params[i][j] == name[j] && fn->params[i][j] != '\0') {
            ++j;
        }
        if (j == name_len && fn->params[i][j] == '\0') {
            return (int)i; /* a parameter: slot 0..5 */
        }
    }
    for (unsigned i = 0; i < fn->nlocals; ++i) {
        size_t j = 0u;
        while (j < name_len && fn->locals[i][j] == name[j] && fn->locals[i][j] != '\0') {
            ++j;
        }
        if (j == name_len && fn->locals[i][j] == '\0') {
            return (int)(i + PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS); /* a local: 6.. */
        }
    }
    return -1;
}

/* add a local slot; -1 when the tables are full */
static int add_local(pymergetic_rxf_intrinsic_compiler_function_t *fn, const char *name,
                     size_t name_len) {
    if (fn->nlocals >= PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_LOCALS) {
        return -1;
    }
    if (name_len >= PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX) {
        return -1;
    }
    for (size_t i = 0; i < name_len; ++i) {
        fn->locals[fn->nlocals][i] = name[i];
    }
    fn->locals[fn->nlocals][name_len] = '\0';
    fn->local_rooms[fn->nlocals] = 8u;  /* the value local's room */
    fn->local_types[fn->nlocals][0] = '\0'; /* plain until 12c says more */
    ++fn->nlocals;
    return 0;
}

/* the tree builder: appends a node, answers its index */
static int add_node(pymergetic_rxf_intrinsic_compiler_function_t *fn, uint8_t kind, uint8_t param,
                    uint64_t number, uint16_t left, uint16_t right) {
    if (fn->nnodes >= PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_NODES) {
        return -1;
    }
    fn->nodes[fn->nnodes].kind = kind;
    fn->nodes[fn->nnodes].param = param;
    fn->nodes[fn->nnodes].number = number;
    fn->nodes[fn->nnodes].left = left;
    fn->nodes[fn->nnodes].right = right;
    ++fn->nnodes;
    return (int)(fn->nnodes - 1u);
}

/* the statement builder: appends a statement, answers its index */
static int add_stmt(pymergetic_rxf_intrinsic_compiler_function_t *fn, uint8_t kind) {
    if (fn->nstmts >= PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_STMTS) {
        return -1;
    }
    fn->stmts[fn->nstmts].kind = kind;
    fn->stmts[fn->nstmts].expr = PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE;
    fn->stmts[fn->nstmts].expr2 = PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE;
    fn->stmts[fn->nstmts].local = 0u;
    fn->stmts[fn->nstmts].base_local = 0u;
    fn->stmts[fn->nstmts].base_is_param = 0u;
    fn->stmts[fn->nstmts].body_start = 0u;
    fn->stmts[fn->nstmts].body_end = 0u;
    fn->stmts[fn->nstmts].else_start = 0u;
    fn->stmts[fn->nstmts].else_end = 0u;
    ++fn->nstmts;
    return (int)(fn->nstmts - 1u);
}

static int parse_expr(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn);
static int parse_factor(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn);

/* the call table (code.md — the alias table): a callee name gets
 * its slot on first call; answers the slot index, -1 when the
 * table is full. */
static int call_slot(pymergetic_rxf_intrinsic_compiler_function_t *fn, const char *name,
                     size_t name_len) {
    for (unsigned i = 0; i < fn->ncalls; ++i) {
        size_t j = 0u;
        while (j < name_len && fn->calls[i][j] == name[j] && fn->calls[i][j] != '\0') {
            ++j;
        }
        if (j == name_len && fn->calls[i][j] == '\0') {
            return (int)i; /* the name has its slot */
        }
    }
    if (fn->ncalls >= PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_CALLS) {
        return -1;
    }
    if (name_len >= PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX) {
        return -1;
    }
    for (size_t i = 0; i < name_len; ++i) {
        fn->calls[fn->ncalls][i] = name[i];
    }
    fn->calls[fn->ncalls][name_len] = '\0';
    ++fn->ncalls;
    return (int)(fn->ncalls - 1u);
}

/* the member-name table (round 10 — the struct round): a field
 * spelling gets its index on first read; answers the index, -1
 * when the table is full. The tree stores NAMES, not offsets —
 * the member-offset decision (the unit docstring). */
static int member_index(pymergetic_rxf_intrinsic_compiler_function_t *fn, const char *name,
                        size_t name_len) {
    for (unsigned i = 0; i < fn->nmembers; ++i) {
        size_t j = 0u;
        while (j < name_len && fn->members[i][j] == name[j] && fn->members[i][j] != '\0') {
            ++j;
        }
        if (j == name_len && fn->members[i][j] == '\0') {
            return (int)i; /* the spelling has its index */
        }
    }
    if (fn->nmembers >= PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_MEMBERS) {
        return -1;
    }
    if (name_len >= PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX) {
        return -1;
    }
    for (size_t i = 0; i < name_len; ++i) {
        fn->members[fn->nmembers][i] = name[i];
    }
    fn->members[fn->nmembers][name_len] = '\0';
    ++fn->nmembers;
    return (int)(fn->nmembers - 1u);
}

/* the unary level: !x, -x, &x, *x, else the factor. Round 7:
 * the address-of answers the slot's ADDRESS (a pointer is a u64,
 * code.md); the deref loads the u64 the pointer names. Round BX:
 * `&slot.field` answers the MEMBER's address — the ADDR_MEMBER
 * node names the base slot and the member-table index (the
 * offset registers the way MEMBER's does). */
static int parse_unary(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn) {
    if (at_punct(p, '&')) {
        next(p);
        if (!at_ident(p)) {
            return -1; /* the address-of names a slot */
        }
        char name[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];
        size_t name_len = p->tok.len;
        for (size_t i = 0; i < name_len; ++i) {
            name[i] = p->tok.text[i];
        }
        next(p);
        int slot = slot_of(fn, name, name_len);
        if (slot < 0) {
            return -1; /* the address-of names a parameter or a local */
        }
        /* round BX — `&slot.field`: the member's address. The
         * field spelling lands in the member-name table; the
         * ADDR_MEMBER node carries its index — the offset is
         * registered knowledge, never baked (round 10's law). */
        if (at_punct(p, '.')) {
            next(p);
            if (!at_ident(p)) {
                return -1; /* the field is a name */
            }
            int mi = member_index(fn, p->tok.text, p->tok.len);
            if (mi < 0) {
                return -1; /* the member table is full */
            }
            next(p);
            return add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADDR_MEMBER,
                            (uint8_t)slot, (uint64_t)mi,
                            PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE,
                            PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE);
        }
        return add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADDR, (uint8_t)slot, 0u,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE);
    }
    if (at_punct(p, '*')) {
        next(p);
        if (!at_ident(p)) {
            return -1; /* the deref names a slot */
        }
        char name[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];
        size_t name_len = p->tok.len;
        for (size_t i = 0; i < name_len; ++i) {
            name[i] = p->tok.text[i];
        }
        next(p);
        int slot = slot_of(fn, name, name_len);
        if (slot < 0) {
            return -1; /* the deref names a parameter or a local */
        }
        return add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_DEREF, (uint8_t)slot, 0u,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE);
    }
    if (at_punct(p, '!')) {
        next(p);
        int inner = parse_unary(p, fn);
        if (inner < 0) {
            return -1;
        }
        return add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NOT, 0u, 0u, (uint16_t)inner,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE);
    }
    if (at_punct(p, '-')) {
        next(p);
        int inner = parse_unary(p, fn);
        if (inner < 0) {
            return -1;
        }
        return add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NEG, 0u, 0u, (uint16_t)inner,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE);
    }
    return parse_factor(p, fn);
}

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
    if (at_ident(p)) {
        /* a name: a parameter, a local, a callee — or a byte
         * load or member base */
        char name[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];
        size_t name_len = p->tok.len;
        for (size_t i = 0; i < name_len; ++i) {
            name[i] = p->tok.text[i];
        }
        next(p);
        if (at_punct(p, '(')) {
            /* IDENT '(' args ')': a call (code.md — the alias
             * table: the binary holds only slot numbers). The
             * argument roots land in the flat call_args table;
             * the CALL node carries its first index there. */
            int slot = slot_of(fn, name, name_len);
            if (slot >= 0) {
                return -1; /* a parameter is not a callee */
            }
            int cs = call_slot(fn, name, name_len);
            if (cs < 0) {
                return -1; /* the call table is full */
            }
            next(p);
            unsigned first_arg = fn->nargs_all;
            if (!at_punct(p, ')')) {
                for (;;) {
                    if (fn->nargs_all
                        >= PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS
                              * PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_CALLS) {
                        return -1;
                    }
                    int a = parse_expr(p, fn);
                    if (a < 0) {
                        return -1;
                    }
                    fn->call_args[fn->nargs_all] = (uint16_t)a;
                    ++fn->nargs_all;
                    if (at_punct(p, ',')) {
                        next(p);
                        continue;
                    }
                    break;
                }
            }
            if (!at_punct(p, ')')) {
                return -1;
            }
            next(p);
            unsigned nargs = fn->nargs_all - first_arg;
            return add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_CALL, (uint8_t)cs,
                            (uint64_t)first_arg, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE,
                            (uint16_t)nargs);
        }
        if (at_punct(p, '[')) {
            /* IDENT '[' expr ']': a byte load */
            int base = slot_of(fn, name, name_len);
            if (base < 0) {
                return -1;
            }
            next(p);
            int index = parse_expr(p, fn);
            if (index < 0) {
                return -1;
            }
            if (!at_punct(p, ']')) {
                return -1;
            }
            next(p);
            uint8_t kind = (base < (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS)
                               ? (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_PARAM
                               : (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_LOCAL;
            return add_node(fn, kind, (uint8_t)base, 0u, (uint16_t)index,
                            PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE);
        }
        if (at_punct(p, '.')) {
            /* IDENT '.' IDENT: a member read (round 10 — the
             * struct round). The base names a slot; the field
             * spelling lands in the member-name table and the
             * MEMBER node carries its index — the offset is
             * knowledge the unit text does not carry (the
             * member-offset decision, the unit docstring), so
             * the tree stays symbolic and the emitter refuses. */
            int base = slot_of(fn, name, name_len);
            if (base < 0) {
                return -1; /* the member base names a slot */
            }
            next(p);
            if (!at_ident(p)) {
                return -1; /* the field is a name */
            }
            int mi = member_index(fn, p->tok.text, p->tok.len);
            if (mi < 0) {
                return -1; /* the member table is full */
            }
            next(p);
            return add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MEMBER, (uint8_t)base,
                            (uint64_t)mi, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE,
                            PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE);
        }
        int slot = slot_of(fn, name, name_len);
        if (slot < 0) {
            return -1; /* an unknown name: refused */
        }
        if (slot < (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) {
            return add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM, (uint8_t)slot, 0u,
                            PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE,
                            PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE);
        }
        /* a local: a PARAM node with the local slot index (the
         * emitter maps slot 6.. to the local stack slots) */
        return add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM, (uint8_t)slot, 0u,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE,
                        PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE);
    }
    if (at_punct(p, '(')) {
        next(p);
        /* '(TYPE) unary' — a cast to a door type (round 10:
         * (uint64_t)x, (size_t)*out). A cast to a door type
         * names no run-time kind — every door value is a u64
         * (code.md) — so the node is the operand alone. */
        skip_const(p);
        if (at_type(p)) {
            next(p);
            if (at_punct(p, '*')) {
                next(p); /* a pointer cast: the star rides the spelling */
            }
            if (!at_punct(p, ')')) {
                return -1; /* the cast closes here */
            }
            next(p);
            return parse_unary(p, fn);
        }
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
    int left = parse_unary(p, fn);
    if (left < 0) {
        return -1;
    }
    for (;;) {
        uint8_t kind = 0xFFu;
        if (at_punct(p, '*')) {
            kind = (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MUL;
        } else if (at_punct(p, '/')) {
            kind = (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_DIV;
        } else if (at_punct(p, '%')) {
            kind = (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MOD;
        } else {
            break;
        }
        next(p);
        int right = parse_unary(p, fn);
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

static int parse_add(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn) {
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

/* the comparison level: non-associative, one per expression */
static int parse_cmp(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn) {
    int left = parse_add(p, fn);
    if (left < 0) {
        return -1;
    }
    uint8_t kind = 0xFFu;
    if (at_punct2(p, '=', '=')) {
        kind = (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_EQ;
    } else if (at_punct2(p, '!', '=')) {
        kind = (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NE;
    } else if (at_punct2(p, '<', '=')) {
        kind = (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LE;
    } else if (at_punct2(p, '>', '=')) {
        kind = (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GE;
    } else if (at_punct(p, '<')) {
        kind = (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LT;
    } else if (at_punct(p, '>')) {
        kind = (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GT;
    }
    if (kind != 0xFFu) {
        next(p);
        int right = parse_add(p, fn);
        if (right < 0) {
            return -1;
        }
        return add_node(fn, kind, 0u, 0u, (uint16_t)left, (uint16_t)right);
    }
    return left;
}

/* the bit-and level (round BX): a & b — the VALUE AND, both
 * sides evaluate, the answer is the bitwise word. C's own
 * precedence: bit-and sits between cmp and &&, never inside a
 * comparison's operand confusion (cmp stays non-associative). */
static int parse_bitand(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn) {
    int left = parse_cmp(p, fn);
    if (left < 0) {
        return -1;
    }
    while (at_punct(p, '&')) {
        next(p);
        int right = parse_cmp(p, fn);
        if (right < 0) {
            return -1;
        }
        left = add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_BIT_AND, 0u, 0u,
                        (uint16_t)left, (uint16_t)right);
        if (left < 0) {
            return -1;
        }
    }
    return left;
}

/* the and level: a && b (short-circuit is round 3's honest form:
 * both evaluate, 0/1 answers — the door bodies want the value) */
static int parse_and(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn) {
    int left = parse_bitand(p, fn);
    if (left < 0) {
        return -1;
    }
    while (at_punct2(p, '&', '&')) {
        next(p);
        int right = parse_bitand(p, fn);
        if (right < 0) {
            return -1;
        }
        left = add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_AND, 0u, 0u, (uint16_t)left,
                        (uint16_t)right);
        if (left < 0) {
            return -1;
        }
    }
    return left;
}

static int parse_expr(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn) {
    int left = parse_and(p, fn);
    if (left < 0) {
        return -1;
    }
    while (at_punct2(p, '|', '|')) {
        next(p);
        int right = parse_and(p, fn);
        if (right < 0) {
            return -1;
        }
        left = add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_OR, 0u, 0u, (uint16_t)left,
                        (uint16_t)right);
        if (left < 0) {
            return -1;
        }
    }
    return left;
}

/* forward: a block is a statement range */
static int parse_block(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn,
                       uint16_t *out_start, uint16_t *out_end);

static int parse_stmt(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn) {
    if (p->err != 0) {
        return -1;
    }
    /* TYPE '*'? IDENT ('=' expr)? ';' — a declaration. Round 7:
     * any door type, an optional pointer star, an optional
     * initialiser (an uninitialised local answers 0 — the frame
     * holds every local from the prologue). A 'const' qualifier
     * rides in front (round 8: the seat's law names it). */
    if (p->err == 0) {
        skip_const(p);
    }
    if (at_type(p)) {
        next(p);
        if (at_punct(p, '*')) {
            next(p); /* a pointer local: the star rides the spelling */
        }
        if (!at_ident(p)) {
            return -1;
        }
        char name[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];
        size_t name_len = p->tok.len;
        for (size_t i = 0; i < name_len; ++i) {
            name[i] = p->tok.text[i];
        }
        next(p);
        int s = add_stmt(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_DECL);
        if (s < 0) {
            return -1;
        }
        if (add_local(fn, name, name_len) != 0) {
            return -1;
        }
        /* the local's slot: the last one added */
        fn->stmts[s].local =
            (uint8_t)(fn->nlocals - 1u + PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS);
        if (at_punct(p, '=')) {
            next(p);
            int e = parse_expr(p, fn);
            if (e < 0) {
                return -1;
            }
            fn->stmts[s].expr = (uint16_t)e;
        } else {
            fn->stmts[s].expr = PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE;
        }
        if (!at_punct(p, ';')) {
            return -1;
        }
        next(p);
        return s;
    }
    /* TYPENAME '*'? IDENT ('=' expr)? ';' — a declaration of a
     * header type (round 10 — the struct round):
     * pymergetic_rxf_intrinsic_core_layout_t lay; The compiler
     * never reads the headers (code.md), so the typedef name is
     * just an identifier it cannot know the layout of. The
     * honest cut (the member-offset decision, the unit
     * docstring): the local gets a plain u64 slot — the same law
     * as every door value — and the tree records the member
     * reads symbolically (the MEMBER node names the field; the
     * emitter refuses). The grammar is positional — TYPENAME
     * IDENT, decided by the token after the first identifier:
     * a second IDENT or a star says "type then name", a '('
     * says a call, an '=' or '[' says an assignment/store. The
     * type spelling rides in no table: nothing of the struct
     * shape enters the tree but the member names. */
    if (at_ident(p)) {
        /* one-step lookahead over a copy of the lexer: the
         * token after the identifier decides the shape — a
         * second IDENT or a star names a declaration, anything
         * else falls through to the statement forms below */
        int is_decl = 0;
        {
            parser_t probe = *p;
            next(&probe);
            if (probe.err == 0 && at_ident(&probe)) {
                is_decl = 1;
            } else if (probe.err == 0 && at_punct(&probe, '*')) {
                parser_t probe2 = probe;
                next(&probe2);
                if (probe2.err == 0 && at_ident(&probe2)) {
                    is_decl = 1;
                }
            }
        }
        if (is_decl) {
            /* the type spelling rides the local's row (round 12c —
             * the room round): the emit matches it against the
             * registered type sizes and reserves the struct's room */
            char tname[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];
            size_t tlen = p->tok.len;
            if (tlen >= PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX) {
                return -1;
            }
            for (size_t i = 0; i < tlen; ++i) {
                tname[i] = p->tok.text[i];
            }
            tname[tlen] = '\0';
            next(p); /* the typedef name: an identifier, layout unknown */
            int pointer_of_type = 0;
            if (at_punct(p, '*')) {
                next(p); /* a pointer of a header type: the star rides the spelling */
                pointer_of_type = 1;
            }
            if (!at_ident(p)) {
                return -1; /* unreachable: the probe said IDENT */
            }
            char name[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];
            size_t name_len = p->tok.len;
            for (size_t i = 0; i < name_len; ++i) {
                name[i] = p->tok.text[i];
            }
            next(p);
            int s = add_stmt(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_DECL);
            if (s < 0) {
                return -1;
            }
            if (add_local(fn, name, name_len) != 0) {
                return -1;
            }
            unsigned lrow = fn->nlocals - 1u;
            fn->stmts[s].local =
                (uint8_t)(lrow + PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS);
            /* the local's room: 8 for a value or a pointer of the
             * type; the struct's registered size for a by-value
             * struct local (round 12c). The room field stays 0 for
             * plain locals — the emit's default law (8) applies. */
            if (!pointer_of_type) {
                size_t n = tlen;
                if (n >= PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX) {
                    n = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX - 1u;
                }
                for (size_t i = 0; i < n; ++i) {
                    fn->local_types[lrow][i] = tname[i];
                }
                fn->local_types[lrow][n] = '\0';
                /* the room is the emit's business (the registered
                 * size); 0 marks "the type table decides" */
                fn->local_rooms[lrow] = 0u;
            }
            if (at_punct(p, '=')) {
                next(p);
                int e = parse_expr(p, fn);
                if (e < 0) {
                    return -1;
                }
                fn->stmts[s].expr = (uint16_t)e;
            } else {
                fn->stmts[s].expr = PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE;
            }
            if (!at_punct(p, ';')) {
                return -1;
            }
            next(p);
            return s;
        }
    }
    /* '*' IDENT '=' expr ';' — a word store through a pointer
     * (round 7: the out-parameter law of the doors). */
    if (at_punct(p, '*')) {
        next(p);
        if (!at_ident(p)) {
            return -1;
        }
        char name[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];
        size_t name_len = p->tok.len;
        for (size_t i = 0; i < name_len; ++i) {
            name[i] = p->tok.text[i];
        }
        int slot = slot_of(fn, name, name_len);
        if (slot < 0) {
            return -1; /* the store names a parameter or a local */
        }
        next(p);
        if (!at_punct(p, '=')) {
            return -1;
        }
        next(p);
        int e = parse_expr(p, fn);
        if (e < 0) {
            return -1;
        }
        int s = add_stmt(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_PSTORE);
        if (s < 0) {
            return -1;
        }
        fn->stmts[s].local = (uint8_t)slot;
        fn->stmts[s].expr = (uint16_t)e;
        if (!at_punct(p, ';')) {
            return -1;
        }
        next(p);
        return s;
    }
    /* 'while' '(' expr ')' block */
    if (at_kw(p, "while")) {
        int s = add_stmt(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE);
        if (s < 0) {
            return -1;
        }
        next(p);
        if (!at_punct(p, '(')) {
            return -1;
        }
        next(p);
        int cond = parse_expr(p, fn);
        if (cond < 0) {
            return -1;
        }
        fn->stmts[s].expr = (uint16_t)cond;
        if (!at_punct(p, ')')) {
            return -1;
        }
        next(p);
        uint16_t bs = 0u;
        uint16_t be = 0u;
        if (parse_block(p, fn, &bs, &be) != 0) {
            return -1;
        }
        fn->stmts[s].body_start = bs;
        fn->stmts[s].body_end = be;
        return s;
    }
    /* 'if' '(' expr ')' block ('else' block)? */
    if (at_kw(p, "if")) {
        int s = add_stmt(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF);
        if (s < 0) {
            return -1;
        }
        next(p);
        if (!at_punct(p, '(')) {
            return -1;
        }
        next(p);
        int cond = parse_expr(p, fn);
        if (cond < 0) {
            return -1;
        }
        fn->stmts[s].expr = (uint16_t)cond;
        if (!at_punct(p, ')')) {
            return -1;
        }
        next(p);
        uint16_t bs = 0u;
        uint16_t be = 0u;
        if (parse_block(p, fn, &bs, &be) != 0) {
            return -1;
        }
        fn->stmts[s].body_start = bs;
        fn->stmts[s].body_end = be;
        if (at_kw(p, "else")) {
            next(p);
            /* the C else-if chain (round 8: the seat's validation
             * walks else-if ladders): an else takes a block or an
             * if — the if is an implicit one-statement else block
             * that owns its own range */
            if (at_kw(p, "if")) {
                int inner = parse_stmt(p, fn);
                if (inner < 0) {
                    return -1;
                }
                fn->stmts[s].else_start = (uint16_t)inner;
                fn->stmts[s].else_end = (uint16_t)(inner + 1);
            } else {
                uint16_t es = 0u;
                uint16_t ee = 0u;
                if (parse_block(p, fn, &es, &ee) != 0) {
                    return -1;
                }
                fn->stmts[s].else_start = es;
                fn->stmts[s].else_end = ee;
            }
        }
        return s;
    }
    /* 'return' expr? ';' */
    if (at_kw(p, "return")) {
        int s = add_stmt(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_RETURN);
        if (s < 0) {
            return -1;
        }
        next(p);
        if (!at_punct(p, ';')) {
            int e = parse_expr(p, fn);
            if (e < 0) {
                return -1;
            }
            fn->stmts[s].expr = (uint16_t)e;
        }
        if (!at_punct(p, ';')) {
            return -1;
        }
        next(p);
        return s;
    }
    /* IDENT ... — an assignment, a byte store, or (round 10) a
     * bare call statement: name(args); — the CALL node built as
     * in an expression, the answer dropped. */
    if (at_ident(p)) {
        char name[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];
        size_t name_len = p->tok.len;
        for (size_t i = 0; i < name_len; ++i) {
            name[i] = p->tok.text[i];
        }
        next(p);
        /* a call statement: the name is not a slot and a '('
         * follows (the call table allots the slot — the same law
         * as inside an expression). Round 10's STMT_EXPR carries
         * the root; the emitter evaluates and drops rax. */
        if (at_punct(p, '(') && slot_of(fn, name, name_len) < 0) {
            int cs = call_slot(fn, name, name_len);
            if (cs < 0) {
                return -1; /* the call table is full */
            }
            next(p);
            unsigned first_arg = fn->nargs_all;
            if (!at_punct(p, ')')) {
                for (;;) {
                    if (fn->nargs_all
                        >= PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS
                              * PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_CALLS) {
                        return -1;
                    }
                    int a = parse_expr(p, fn);
                    if (a < 0) {
                        return -1;
                    }
                    fn->call_args[fn->nargs_all] = (uint16_t)a;
                    ++fn->nargs_all;
                    if (at_punct(p, ',')) {
                        next(p);
                        continue;
                    }
                    break;
                }
            }
            if (!at_punct(p, ')')) {
                return -1;
            }
            next(p);
            int c = add_node(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_CALL, (uint8_t)cs,
                             (uint64_t)first_arg, PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE,
                             (uint16_t)(fn->nargs_all - first_arg));
            if (c < 0) {
                return -1;
            }
            int s = add_stmt(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_EXPR);
            if (s < 0) {
                return -1;
            }
            fn->stmts[s].expr = (uint16_t)c;
            if (!at_punct(p, ';')) {
                return -1;
            }
            next(p);
            return s;
        }
        int base = slot_of(fn, name, name_len);
        if (base < 0) {
            return -1; /* an unknown name */
        }
        if (at_punct(p, '[')) {
            /* a byte store: base[index] = value; */
            int s = add_stmt(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_STORE);
            if (s < 0) {
                return -1;
            }
            fn->stmts[s].base_local = (uint8_t)base;
            fn->stmts[s].base_is_param =
                (base < (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) ? 1u : 0u;
            next(p);
            int index = parse_expr(p, fn);
            if (index < 0) {
                return -1;
            }
            fn->stmts[s].expr = (uint16_t)index;
            if (!at_punct(p, ']')) {
                return -1;
            }
            next(p);
            if (!at_punct(p, '=')) {
                return -1;
            }
            next(p);
            int value = parse_expr(p, fn);
            if (value < 0) {
                return -1;
            }
            fn->stmts[s].expr2 = (uint16_t)value;
            if (!at_punct(p, ';')) {
                return -1;
            }
            next(p);
            return s;
        }
        /* an assignment: name = value; */
        int s = add_stmt(fn, PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_ASSIGN);
        if (s < 0) {
            return -1;
        }
        fn->stmts[s].local = (uint8_t)base;
        if (!at_punct(p, '=')) {
            return -1;
        }
        next(p);
        int value = parse_expr(p, fn);
        if (value < 0) {
            return -1;
        }
        fn->stmts[s].expr = (uint16_t)value;
        if (!at_punct(p, ';')) {
            return -1;
        }
        next(p);
        return s;
    }
    return -1; /* not a statement of the subset */
}

static int parse_block(parser_t *p, pymergetic_rxf_intrinsic_compiler_function_t *fn,
                       uint16_t *out_start, uint16_t *out_end) {
    if (!at_punct(p, '{')) {
        return -1;
    }
    next(p);
    *out_start = (uint16_t)fn->nstmts;
    while (!at_punct(p, '}')) {
        if (p->tok.kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_END) {
            return -1; /* the block never closed */
        }
        if (parse_stmt(p, fn) < 0) {
            return -1;
        }
    }
    *out_end = (uint16_t)fn->nstmts;
    next(p);
    return 0;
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

    /* the return type (any door type — a u64 at run time), then
     * the name. Round 7: the doors return int and size_t too; a
     * 'const' qualifier may ride in front (round 8). */
    skip_const(&p);
    if (!at_type(&p)) {
        return -1;
    }
    next(&p);
    if (!at_ident(&p)) {
        return -1;
    }
    size_t n = p.tok.len;
    for (size_t i = 0; i < n; ++i) {
        out->name[i] = p.tok.text[i];
    }
    out->name[n] = '\0';
    next(&p);

    /* (uint64_t a, ...) */
    if (!at_punct(&p, '(')) {
        return -1;
    }
    next(&p);
    out->nparams = 0u;
    out->nlocals = 0u;
    out->nstmts = 0u;
    out->nnodes = 0u;
    out->ncalls = 0u;
    out->nargs_all = 0u;
    out->nmembers = 0u;
    for (unsigned i = 0u; i < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS; ++i) {
        out->param_is_ptr[i] = 0u; /* round BX: no u64 pointer seen yet */
    }
    if (!at_punct(&p, ')')) {
        for (;;) {
            skip_const(&p);
            if (!at_type(&p)) {
                return -1;
            }
            /* round BX — the WORD-STORE table: the param's
             * declared TYPE keyword names the pointee's width.
             * A u64 kind (uint64_t, size_t, int — every door
             * value is a u64, code.md) behind a star makes the
             * store-through (`base[i] = v`) a WORD store; the
             * byte/fixed widths keep the byte-store law
             * (field_set's uint8_t *at). */
            int is_word_kind = 0;
            if (at_kw(&p, "uint64_t") || at_kw(&p, "size_t") || at_kw(&p, "int")) {
                is_word_kind = 1;
            }
            next(&p);
            int is_ptr = 0;
            if (at_punct(&p, '*')) {
                /* a pointer parameter: the star rides the spelling */
                next(&p);
                is_ptr = 1;
            }
            is_ptr = is_ptr && is_word_kind; /* the u64 pointer: the word-store base */
            if (!at_ident(&p)) {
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
            out->param_is_ptr[out->nparams] = (uint8_t)is_ptr; /* round BX */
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

    /* the body block */
    uint16_t bs = 0u;
    uint16_t be = 0u;
    if (parse_block(&p, out, &bs, &be) != 0) {
        return -1;
    }
    if (p.tok.kind != PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_END) {
        return -1; /* more text than one function: refused (round 2) */
    }
    return 0;
}
