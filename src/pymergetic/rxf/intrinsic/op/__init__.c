/* pymergetic.rxf.intrinsic.op — the package's unit: the slot
 * spelling table (the one shared helper of the cluster).
 *
 * The header is the C face (__init__.h); the leaves are the
 * doors. This unit holds what every caller of the cluster
 * shares: the slot → spelling map, the table lower's alias
 * wiring and the tests walk (module-layout.md — the package
 * unit law).
 */
#include "pymergetic/rxf/intrinsic/op/__init__.h"

#include <stddef.h>

/* the door spelling a slot names, in slot order (lower.h — the
 * operator slots; the spelling is the leaf name of the door) */
static const char *const OP_NAMES[PYMERGETIC_RXF_INTRINSIC_OP_COUNT] = {
    "word_add", "word_sub",   "word_mul",   "word_div",   "word_mod",
    "word_lt",   "word_gt",    "word_le",    "word_ge",    "word_eq",
    "word_ne",   "word_not",   "word_neg",   "field_get",  "field_set",
    "value_copy",
};

const char *pymergetic_rxf_intrinsic_op_name_of(uint64_t slot) {
    if (slot >= PYMERGETIC_RXF_INTRINSIC_OP_COUNT) {
        return 0;
    }
    return OP_NAMES[slot];
}
