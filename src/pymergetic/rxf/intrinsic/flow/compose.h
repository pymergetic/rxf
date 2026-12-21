/* pymergetic.rxf.intrinsic.flow.compose — lay a composed
 * function onto the band (flow.md — the doors this needs).
 *
 * A composed function has no source and no binary (code.md —
 * Intrinsic and function: "a composed function carries none" of
 * the code objects): its body is the STEP STREAM in the payload
 * of its Impl. This door lays the two objects:
 *
 *   Face   — the name's carrier (version.face.current -> the Impl)
 *   Impl   — version.impl.bind -> the Face; the steps as payload
 *
 * The steps are caller-owned words (the translator builds them);
 * this door is the writer primitive of composition, the same law
 * as core.make for objects and compiler.link for intrinsics.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_FLOW_COMPOSE_H
#define PYMERGETIC_RXF_INTRINSIC_FLOW_COMPOSE_H

#include "pymergetic/rxf/intrinsic/flow/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the answer: the two objects of the function */
typedef struct {
    uint64_t face_id;  /* the Face's id */
    size_t face_off;   /* where it landed */
    uint64_t impl_id;  /* the Impl's id */
    size_t impl_off;   /* where it landed */
} pymergetic_rxf_intrinsic_flow_composed_t;

/* Lay a composed function: a Face (the name bytes ride as the
 * object's name — find walks them) and its first Impl, bound to
 * the Face (version.impl.bind), current on the Face
 * (version.face.current), the step stream as the Impl's payload.
 * The ids come from the mint; the index upkeep is the caller's.
 * Returns 0 on success; -1 when the band lacks room. */
int pymergetic_rxf_intrinsic_flow_compose_make(
    uint8_t *band, size_t band_len, size_t *io_frontier, const uint8_t *name, size_t name_len,
    const uint64_t *steps, size_t steps_words,
    pymergetic_rxf_intrinsic_flow_composed_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::flow {
using composed_t = pymergetic_rxf_intrinsic_flow_composed_t;

static inline int compose_make(uint8_t *band, size_t band_len, size_t &frontier,
                               const uint8_t *name, size_t name_len, const uint64_t *steps,
                               size_t steps_words, composed_t &out) {
    return pymergetic_rxf_intrinsic_flow_compose_make(
        band, band_len, &frontier, name, name_len, steps, steps_words, &out
    );
}
} /* namespace pymergetic::rxf::intrinsic::flow */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_FLOW_COMPOSE_H */
