/* pymergetic.rxf.intrinsic.run.make — create a run: the temp
 * object with the machine stack as payload.
 *
 * The job (docs/specs/architecture/intrinsics.md — The async
 * runner): one run per call — the exception of the stackless
 * band. The run is an instance like any other: identity.me,
 * type.impl pinned at create (types/run), ring.inst.prev/next
 * close it into the Impl's run ring; the payload is the machine
 * stack of this call, the continuation word at its start
 * (types/run.h: continuation at payload offset 0, empty means a
 * fresh call).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_RUN_MAKE_H
#define PYMERGETIC_RXF_INTRINSIC_RUN_MAKE_H

#include "pymergetic/rxf/intrinsic/run/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Create a run of the Impl (its binary runs on this stack): mint
 * the id, write the object (identity.me, ring.inst.prev/next
 * self-closed for round 1 — the Impl's run ring is a later
 * round's insert), zero the continuation word at the payload
 * start, lay it on fresh space. stack_bytes names the stack room
 * (the payload size). Returns 0 on success; -1 when the Impl
 * does not resolve or the band lacks room. */
int pymergetic_rxf_intrinsic_run_make(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t impl_id, size_t stack_bytes,
    pymergetic_rxf_intrinsic_run_made_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::run {
static inline int make(uint8_t *band, size_t band_len, size_t &frontier, uint64_t impl_id,
                       size_t stack_bytes, made_t &out) {
    return pymergetic_rxf_intrinsic_run_make(band, band_len, &frontier, impl_id, stack_bytes,
                                             &out);
}
} /* namespace pymergetic::rxf::intrinsic::run */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_RUN_MAKE_H */
