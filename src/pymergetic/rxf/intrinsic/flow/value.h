/* pymergetic.rxf.intrinsic.flow.value — box a u64 as an object:
 * the literal door of composition (flow.md — the doors this
 * needs).
 *
 * A variable IS an object (code.md — Intrinsic and function:
 * "its variables are objects in the band"). This door makes the
 * smallest value object: identity.me, one payload word. Literals,
 * call results, branch conditions — they are all value objects;
 * word_get/word_set reach the payload word through the place
 * arithmetic, no new word doors.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_FLOW_VALUE_H
#define PYMERGETIC_RXF_INTRINSIC_FLOW_VALUE_H

#include "pymergetic/rxf/intrinsic/flow/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the answer: where the value landed */
typedef struct {
    uint64_t id;     /* the minted id */
    size_t off;      /* the band offset */
} pymergetic_rxf_intrinsic_flow_value_made_t;

/* Make a value object: mint the id, lay the object (identity.me,
 * the u64 as the one-word payload) on fresh space. The index
 * upkeep (the mint table) is index.build/save's business — the
 * caller wires it the writer's way. Returns 0 on success; -1
 * when the band lacks room. */
int pymergetic_rxf_intrinsic_flow_value_make(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t v,
    pymergetic_rxf_intrinsic_flow_value_made_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::flow {
using value_made_t = pymergetic_rxf_intrinsic_flow_value_made_t;

static inline int value_make(uint8_t *band, size_t band_len, size_t &frontier, uint64_t v,
                             value_made_t &out) {
    return pymergetic_rxf_intrinsic_flow_value_make(band, band_len, &frontier, v, &out);
}
} /* namespace pymergetic::rxf::intrinsic::flow */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_FLOW_VALUE_H */
