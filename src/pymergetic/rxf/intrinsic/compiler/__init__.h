/* pymergetic.rxf.intrinsic.compiler — the C face of the compiler.
 *
 * The cluster (docs/specs/architecture/intrinsics.md — The
 * compiler): compile, lex, parse, emit. The compiler is code.md's
 * compiler-as-intrinsic: it reads sources and writes new
 * binaries. Its parts are jobs of their own — the floor offers
 * its stages as Faces so upgrades re-point one at a time.
 *
 * This header is the package face: the shared shapes — the token
 * of the lexer, the tree of the parser — nothing here compiles
 * into a unit of its own.
 *
 * The language is the snippet C of the floor (intrinsics.md —
 * The canonical accessors: no libc, no builtins). Round 1 of the
 * parser carries the subset the docs' own doors read: a function
 * of u64 parameters with a return expression of + - * over
 * parameters and numbers. Later rounds grow the subset; the
 * emit for x86_64 is real machine code, aarch64 and wasm32 are
 * the cross-emit rounds to come.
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

/* the parse tree: one function of the subset (round 1)
 *
 *   uint64_t name(uint64_t a, uint64_t b) { return a + b * 2; }
 *
 * The nodes are one array; a child is an index into it, 0xFFFF
 * when a side is empty. Streaming law (intrinsics.md): a small
 * stack is part of the job — the tree has room for a fixed
 * number of nodes, the parser refuses what does not fit. */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS 6u   /* the SysV argument registers */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_NODES 64u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE 0xFFFFu

/* the node kinds */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NUMBER 0u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM 1u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADD 2u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_SUB 3u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MUL 4u

typedef struct {
    uint8_t kind;    /* NODE_*: what it is */
    uint8_t param;   /* NODE_PARAM: the parameter index */
    uint64_t number; /* NODE_NUMBER: the value */
    uint16_t left;   /* the left child, NODE_NONE when a leaf */
    uint16_t right;  /* the right child, NODE_NONE when a leaf */
} pymergetic_rxf_intrinsic_compiler_node_t;

typedef struct {
    char name[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];  /* the function name */
    unsigned nparams;                                        /* how many parameters */
    char params[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS][PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];
    unsigned nnodes;                                         /* how many tree nodes */
    pymergetic_rxf_intrinsic_compiler_node_t nodes[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_NODES];
} pymergetic_rxf_intrinsic_compiler_function_t;

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compiler {
using token_t = pymergetic_rxf_intrinsic_compiler_token_t;
using node_t = pymergetic_rxf_intrinsic_compiler_node_t;
using function_t = pymergetic_rxf_intrinsic_compiler_function_t;

inline constexpr unsigned token_end = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_END;
inline constexpr unsigned token_ident = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT;
inline constexpr unsigned token_number = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_NUMBER;
inline constexpr unsigned token_punct = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT;
inline constexpr unsigned token_keyword = PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD;
} /* namespace pymergetic::rxf::intrinsic::compiler */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPILER_PACKAGE_H */
