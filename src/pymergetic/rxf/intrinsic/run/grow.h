/* pymergetic.rxf.intrinsic.run.grow — a run that overflows is
 * made anew: copy the live frames, rebind.
 *
 * The job (docs/specs/architecture/intrinsics.md — The async
 * runner; code.md — Growth is an alloc): no slack word, no
 * special growth rule — a bigger run is made, the bytes copy,
 * the run ring rebinds. This is the same law as every growth:
 * what does not fit where it stands is made anew.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_RUN_GROW_H
#define PYMERGETIC_RXF_INTRINSIC_RUN_GROW_H

#include "pymergetic/rxf/intrinsic/run/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Grow the run (by id): make a new run with stack_bytes room (a
 * size >= the old), copy the old payload (the live frames) into
 * the new, keep the id (the index stays — only the place moves;
 * the old bytes are the allocation's business). The new run
 * lands on fresh space. Returns 0 on success; -1 when the run
 * does not resolve or the band lacks room. out answers where the
 * grown run landed. */
int pymergetic_rxf_intrinsic_run_grow(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t run_id, size_t stack_bytes,
    pymergetic_rxf_intrinsic_run_made_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::run {
static inline int grow(uint8_t *band, size_t band_len, size_t &frontier, uint64_t run_id,
                       size_t stack_bytes, made_t &out) {
    return pymergetic_rxf_intrinsic_run_grow(band, band_len, &frontier, run_id, stack_bytes, &out);
}
} /* namespace pymergetic::rxf::intrinsic::run */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_RUN_GROW_H */
