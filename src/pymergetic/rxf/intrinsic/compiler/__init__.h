/* pymergetic.rxf.intrinsic.compiler — the C face of the compiler.
 *
 * The cluster (docs/specs/architecture/intrinsics.md — The
 * compiler): compile, lex, parse, emit. The compiler is code.md's
 * compiler-as-intrinsic: it reads sources and writes new
 * binaries. Its parts are jobs of their own — the floor offers
 * its stages as Faces so upgrades re-point one at a time.
 *
 * This header is the package face: the shared shapes — the token
 * of the lexer, the tree and the statements of the parser —
 * nothing here compiles into a unit of its own.
 *
 * The language is the snippet C of the floor (intrinsics.md —
 * The canonical accessors: no libc, no builtins). Round 2
 * carries the subset a real door body needs:
 *
 *   uint64_t copy(uint64_t dst, uint64_t src, uint64_t n) {
 *       uint64_t i = 0;
 *       while (i < n) {
 *           dst[i] = src[i];
 *           i = i + 1;
 *       }
 *       return n;
 *   }
 *
 * — local variables with assignment, while and if/else over the
 * comparisons (== != < > <= >=), byte loads and stores through
 * `name[expr]` (a pointer is a u64), the arithmetic of round 1
 * (+ - *) over parameters, locals and numbers, and return with
 * or without a value. Later rounds grow the subset; the emit for
 * x86_64 is real machine code, aarch64 and wasm32 are the
 * cross-emit rounds to come.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPILER_PACKAGE_H
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_PACKAGE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the token kinds of the lexer */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_END 0u    /* the text is over */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT 1u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_NUMBER 2u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT 3u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD 4u

/* the token: one lex step answers one of these */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX 64u
typedef struct {
    uint8_t kind;   /* TOKEN_*: what it is */
    char text[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX]; /* the spelling */
    size_t len;     /* the spelling length */
    uint64_t value; /* TOKEN_NUMBER: the value */
} pymergetic_rxf_intrinsic_compiler_token_t;

/* the parse tree: one function of the subset (round 2)
 *
 * The expressions are one node array in post-order (a node's
 * children come before it — the shape the emitter walks); a
 * statement points at expression roots by index. The statements
 * are one array; a block (the body of a while or if) is a range
 * of statement indices. Streaming law (intrinsics.md): a small
 * stack is part of the job — the parser refuses what does not
 * fit. */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS 6u   /* the SysV argument registers */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_LOCALS 8u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_NODES 128u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_STMTS 64u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE 0xFFFFu
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_NONE 0xFFFFu

/* the expression node kinds */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NUMBER 0u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM 1u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADD 2u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_SUB 3u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MUL 4u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LT 5u       /* a < b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GT 6u       /* a > b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LE 7u       /* a <= b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GE 8u       /* a >= b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_EQ 9u       /* a == b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NE 10u      /* a != b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_PARAM 11u /* param[expr]: a byte load */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_LOCAL 12u /* local[expr]: a byte load */

/* the expression node: `param` doubles as the base slot index of
 * an INDEX_* node; `number` is the value of a NUMBER node. */
typedef struct {
    uint8_t kind;    /* NODE_*: what it is */
    uint8_t param;   /* NODE_PARAM / INDEX_*: the slot index */
    uint64_t number; /* NODE_NUMBER: the value */
    uint16_t left;   /* the left child, NODE_NONE when a leaf */
    uint16_t right;  /* the right child, NODE_NONE when a leaf */
} pymergetic_rxf_intrinsic_compiler_node_t;

/* the statement kinds */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_DECL 0u    /* uint64_t x = e; */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_ASSIGN 1u  /* x = e; */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_STORE 2u   /* x[e] = v; — a byte store */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE 3u   /* while (e) block */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF 4u      /* if (e) block (else block)? */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_RETURN 5u /* return e?; */

/* the statement: what it says, with the expression roots and
 * block ranges it needs. A range [start, end) names statements
 * of the same function array; an empty else is start == end. */
typedef struct {
    uint8_t kind;         /* STMT_*: what it is */
    uint16_t expr;        /* the main expression root (cond/init/rhs/return/index) */
    uint16_t expr2;       /* STMT_STORE: the value expression root */
    uint8_t local;        /* DECL/ASSIGN: the local slot */
    uint8_t base_local;   /* STORE/INDEX: the base slot (a param or a local) */
    uint8_t base_is_param; /* STORE: 1 when the base names a parameter */
    uint16_t body_start;  /* WHILE: the body; IF: the then branch */
    uint16_t body_end;
    uint16_t else_start;  /* IF: the else branch (== else_end when none) */
    uint16_t else_end;
} pymergetic_rxf_intrinsic_compiler_stmt_t;

typedef struct {
    char name[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];  /* the function name */
    unsigned nparams;                                        /* how many parameters */
    char params[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS][PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];
    unsigned nlocals;                                        /* how many local slots */
    char locals[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_LOCALS][PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];
    unsigned nstmts;                                         /* how many statements */
    pymergetic_rxf_intrinsic_compiler_stmt_t stmts[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_STMTS];
    unsigned nnodes;                                         /* how many tree nodes */
    pymergetic_rxf_intrinsic_compiler_node_t nodes[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_NODES];
} pymergetic_rxf_intrinsic_compiler_function_t;

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compiler {
using token_t = pymergetic_rxf_intrinsic_compiler_token_t;
using node_t = pymergetic_rxf_intrinsic_compiler_node_t;
using stmt_t = pymergetic_rxf_intrinsic_compiler_stmt_t;
using function_t = pymergetic_rxf_intrinsic_compiler_function_t;

inline constexpr unsigned token_end = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_END;
inline constexpr unsigned token_ident = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT;
inline constexpr unsigned token_number = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_NUMBER;
inline constexpr unsigned token_punct = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT;
inline constexpr unsigned token_keyword = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD;
} /* namespace pymergetic::rxf::intrinsic::compiler */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPILER_PACKAGE_H */
