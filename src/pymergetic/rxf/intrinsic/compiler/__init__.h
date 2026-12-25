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
 * The canonical accessors: no libc, no builtins). Round 3 adds
 * the call (code.md — the alias table: the unit calls slots,
 * never ids; every distinct callee name gets one slot, the CALL
 * nodes carry the slot index, the Impl's code.alias.count pairs
 * (slot, Impl id) name the targets — the binary holds only slot
 * numbers) and the logic words a door body speaks: && || !
 * over the comparisons, / % and the unary minus. Round 2
 * carried the subset a real door body needs:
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
 * or without a value. Round 10 grows the subset to the struct
 * shape of the real door bodies (see the NODE_MEMBER law below
 * for the honesty cut): typedef-name locals, member reads, the
 * cast to a door type and the bare call statement. Round BX
 * grows the bitwise words the door bodies speak: the value AND
 * `a & b` (NODE_BIT_AND — precedence between cmp and &&), the
 * address-of-member `&slot.field` (NODE_ADDR_MEMBER — the
 * registered offset rides the address), and the word store
 * through a pointer param whose pointee is a u64 kind
 * (`out_ids[i] = v`; a byte pointee keeps the byte-store law).
 * Later rounds
 * grow the subset further; the emit for x86_64 is real machine
 * code, aarch64 and wasm32 are the cross-emit rounds to come.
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
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT 1u  /* a name: [A-Za-z_][A-Za-z0-9_]* */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_NUMBER 2u /* a decimal literal, the value in `value` */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT 3u  /* an operator or a bracket: + - * ( ) [ ] ; , etc. */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD 4u /* a word of the language: while if return uint64_t ... */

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
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_LOCALS 64u /* round 8: the seat's validation walk */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_NODES 512u /* round 8: the seat's validation walk */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_STMTS 128u /* round 8: the seat carries 50+ statements */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_CALLS 8u    /* the unit calls at most this many slots */
/* round 10: the distinct field names a unit reads — the core
 * layout alone carries 20+ (total_len, header, payload_off, ...)
 * and a door reads a few types, never many at once */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_MEMBERS 32u  /* the member-name table's room: distinct field spellings a tree may record */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE 0xFFFFu /* the no-node mark: a leaf's children point here */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_NONE 0xFFFFu /* the no-statement mark: an empty else arm's end */

/* the expression node kinds */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NUMBER 0u /* a literal: the value in `number` */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM 1u  /* a parameter read: the slot index in `param` */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADD 2u    /* a + b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_SUB 3u    /* a - b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MUL 4u    /* a * b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LT 5u       /* a < b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GT 6u       /* a > b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LE 7u       /* a <= b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GE 8u       /* a >= b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_EQ 9u       /* a == b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NE 10u      /* a != b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_PARAM 11u /* param[expr]: a byte load */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_LOCAL 12u /* local[expr]: a byte load */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_CALL 13u        /* name(args): a slot call */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_AND 14u          /* a && b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_OR 15u           /* a || b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NOT 16u           /* !a */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_DIV 17u          /* a / b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MOD 18u          /* a % b */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NEG 19u          /* -a */
/* round 7 (the door shape): a pointer is a u64 (code.md) — the
 * address-of and the deref are value words like any other */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADDR 20u  /* &param or &local */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_DEREF 21u  /* *param or *local: a u64 load */
/* round 10 (the struct round): the door bodies read struct
 * VALUES of types the headers define (layout_t lay; lay.total_len).
 * The compiler never reads the headers (code.md — the include
 * list is Impl metadata, the unit text names the doors), so the
 * byte offset of a field is KNOWLEDGE THE UNIT TEXT DOES NOT
 * CARRY. The honest cut: the parser records the access
 * symbolically — the MEMBER node names the base slot (param)
 * and the field's index in the member-name table (number) — and
 * the emitter REFUSES the kind (the default case): the binary
 * must not bake a guessed offset (code.md — Binary: the bytes
 * hold nothing the band cannot check). A later layout-aware
 * round registers the offsets (beside the alias pairs, the same
 * pinning law) and wires the load. */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MEMBER 22u      /* slot.field: a value read */
/* round BX (the bitwise round): the value words the door bodies
 * speak — the bitwise AND of two values ((c & 0x40) == 0) and
 * the address-of-member read (&reg.header, a pointer handed a
 * callee). The BIT_AND node is the VALUE AND (both sides
 * evaluate; the NODE_AND of round 3 keeps its 0/1 law over the
 * comparisons); the ADDR_MEMBER node carries the base slot
 * (param) and the field's member-table index (number) — the
 * offset registers the same way MEMBER's does, and the emitter
 * lays lea rax, [base_room + registered_offset]. */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_BIT_AND 23u     /* a & b: the bitwise value AND */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADDR_MEMBER 24u /* &slot.field: the address */

/* the expression node: `param` doubles as the base slot index of
 * an INDEX_* node and the SLOT index of a CALL node; `number` is
 * the value of a NUMBER node. A CALL's children are its argument
 * expressions (post-order, left to right), its right the count. */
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
/* round 7: a word store through a pointer parameter — *out = e;
 * `local` names the pointer's slot */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_PSTORE 6u  /* *IDENT = expr; */
/* round 10 (the struct round): a bare call as a statement —
 * name(args); — the answer is dropped (the door helpers answer
 * status ints the unit usually reads inside if; a bare call
 * statement says the unit trusts the helper). The expr root is
 * the CALL node; the emitter evaluates it and drops rax. */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_EXPR 7u    /* expr; — the answer dropped */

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
    uint16_t body_end;    /* WHILE/IF: the block's end (exclusive): [start, end) */
    uint16_t else_start;  /* IF: the else branch (== else_end when none) */
    uint16_t else_end;    /* IF: the else block's end (exclusive); == else_start when the arm is empty */
} pymergetic_rxf_intrinsic_compiler_stmt_t;

typedef struct {
    char name[PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX];  /* the function name */
    unsigned nparams;                                        /* how many parameters */
    char params[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS][PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX]; /* the parameter spellings, slot order */
    /* round BX: the WORD-STORE table. A store through a pointer
     * param (`base[i] = v`) writes one u64 ONLY when the base's
     * declared pointee is a u64 kind (uint64_t/size_t/int —
     * every door value is a u64, code.md); a byte pointee
     * (uint8_t, the fixed widths) keeps the byte-store law —
     * field_set's `at[i] = v` stays a byte store, mint_pool's
     * `out_ids[i] = v` is the word store. The table records the
     * parse's answer: 1 when the param's type is a u64 pointer
     * (the star plus the u64 kind), 0 otherwise. */
    uint8_t param_is_ptr[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS]; /* 1 when the pointee is a u64 kind */
    unsigned nlocals;                                        /* how many local slots */
    char locals[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_LOCALS][PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX]; /* the local spellings, slot order */
    /* round 12c (the room round): each local's ROOM in bytes — a
     * plain value local holds 8 (one u64); a struct local holds the
     * registered size (the emit ABI's type table names it). The
     * frame reserves the sum; the member offsets read inside the
     * local's own room. */
    uint32_t local_rooms[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_LOCALS]; /* each local's frame room in bytes (a plain local: 8) */
    /* each local's TYPE spelling ("" for a plain value local): the
     * emit matches it against the registered type sizes */
    char local_types[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_LOCALS][PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX]; /* each local's type spelling ("" for a plain u64 local) */
    unsigned nstmts;                                         /* how many statements */
    pymergetic_rxf_intrinsic_compiler_stmt_t stmts[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_STMTS]; /* the statement array */
    unsigned nnodes;                                         /* how many tree nodes */
    pymergetic_rxf_intrinsic_compiler_node_t nodes[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_NODES]; /* the expression tree, post-order */
    /* the call table (code.md — the alias table): the unit calls
     * slots, never ids. Every distinct callee name gets one
     * slot; the CALL node carries the slot index (its `param`),
     * the first argument root in `left`, the argument count in
     * `right`. The Impl's code.alias.count pairs (slot, Impl
     * id) name the targets — the binary holds only the slot
     * numbers. */
    unsigned ncalls;                                         /* how many slots the unit calls */
    char calls[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_CALLS][PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX]; /* the callee spelling of each slot */
    /* the flat argument roots of every CALL node: the CALL's
     * `number` field names its first index here; `right` the
     * count. The arguments are complete subtrees. */
    unsigned nargs_all;                    /* how many arg roots the table holds */
    uint16_t call_args[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS * PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_CALLS]; /* the CALL nodes' argument roots, flat */
    /* the member-name table (round 10 — the struct round): the
     * door bodies read slot.field of struct types the headers
     * define; the compiler never reads the headers (code.md), so
     * the tree records the FIELD NAME, not a byte offset. Every
     * distinct spelling gets one index; the MEMBER node's
     * `number` names it. The emitter refuses (no offset was
     * registered); a later layout-aware round reads this table
     * beside the alias pairs. */
    unsigned nmembers;                     /* how many distinct field names the tree read */
    char members[PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_MEMBERS][PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX]; /* the distinct field spellings, index order */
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
