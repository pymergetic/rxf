/* The C face of the package pymergetic.rxf.intrinsic.op — the
 * operator doors (docs/specs/architecture/language.md — the
 * operator doors; docs/specs/architecture/intrinsics.md — the
 * op cluster).
 *
 * One intrinsic per operator of the rxf language: word.add …
 * value.copy. The translator lowers every operator to a call
 * step with a SLOT INDEX (lower.h); the runner resolves the
 * slot through the alias table on the composed Impl
 * (code.alias.count) to one of these doors' Impls and calls its
 * binary for the running arch.
 *
 * THE DOOR LAWS (intrinsics.md): canonical types only — every
 * argument and every answer is a u64; streaming — no unit
 * slurps, the bodies are one pass; no libc — the snippet
 * primitives of intrinsic/core are the only helpers.
 *
 * THE BODY SPLIT (the runner's law, this cluster's header): the
 * doors do PLACE arithmetic, the runner does ID arithmetic. A
 * word door takes the operand words; a field/value door takes
 * the resolved place (a pointer to the first byte) and the
 * width — the runner resolves ids through the index pairs and
 * field offsets through the layout words, then the door runs.
 * That keeps every body inside the compilable subset (the
 * floor compiler emits each door's binary from its own .c
 * text) and keeps the band walk — lookup, word_get, the
 * offset/width reads — in the runner, where it already lives.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_OP_PACKAGE_H
#define PYMERGETIC_RXF_INTRINSIC_OP_PACKAGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the operator slots (lower.h carries the same order — this
 * package's doors are the slot targets; the slot list is the
 * language's, the door set is the cluster's) */
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_ADD 0u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_SUB 1u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_MUL 2u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_DIV 3u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_MOD 4u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_LT 5u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_GT 6u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_LE 7u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_GE 8u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_EQ 9u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_NE 10u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_NOT 11u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_NEG 12u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_FIELD_GET 13u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_FIELD_SET 14u
#define PYMERGETIC_RXF_INTRINSIC_OP_SLOT_VALUE_COPY 15u

/* the door count and the slot's spelling, for the callers that
 * walk the cluster (lower's alias wiring, the seed, the tests) */
#define PYMERGETIC_RXF_INTRINSIC_OP_COUNT 16u

/* the name of the door a slot names: "word_add", "field_set",
 * "value_copy", … — the leaf spelling after the cluster path.
 * Answers the spelling and its length; 0 when the slot is not
 * one of the operator doors. */
const char *pymergetic_rxf_intrinsic_op_name_of(uint64_t slot);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::op {
inline constexpr uint64_t slot_word_add = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_ADD;
inline constexpr uint64_t slot_word_sub = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_SUB;
inline constexpr uint64_t slot_word_mul = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_MUL;
inline constexpr uint64_t slot_word_div = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_DIV;
inline constexpr uint64_t slot_word_mod = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_MOD;
inline constexpr uint64_t slot_word_lt = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_LT;
inline constexpr uint64_t slot_word_gt = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_GT;
inline constexpr uint64_t slot_word_le = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_LE;
inline constexpr uint64_t slot_word_ge = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_GE;
inline constexpr uint64_t slot_word_eq = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_EQ;
inline constexpr uint64_t slot_word_ne = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_NE;
inline constexpr uint64_t slot_word_not = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_NOT;
inline constexpr uint64_t slot_word_neg = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_NEG;
inline constexpr uint64_t slot_field_get = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_FIELD_GET;
inline constexpr uint64_t slot_field_set = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_FIELD_SET;
inline constexpr uint64_t slot_value_copy = PYMERGETIC_RXF_INTRINSIC_OP_SLOT_VALUE_COPY;

inline constexpr uint64_t op_count = PYMERGETIC_RXF_INTRINSIC_OP_COUNT;
} /* namespace pymergetic::rxf::intrinsic::op */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_OP_PACKAGE_H */
