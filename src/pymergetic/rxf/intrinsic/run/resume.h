/* pymergetic.rxf.intrinsic.run.resume — the ordinary call: bind,
 * pin, enter at the continuation.
 *
 * The job (docs/specs/architecture/intrinsics.md — The async
 * runner; code.md — Parking): the next caller resolves the Impl
 * through the slot as with any call, +1s the run, enters at the
 * entry with a fresh sp read from the run object. The entry
 * checks the continuation word: empty means a fresh call, an
 * offset means jump to the resume point — at whatever place the
 * run sits now. The host seat answers the bind: the continuation
 * word and the pin; the machine jump is the firmware seat's.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_RUN_RESUME_H
#define PYMERGETIC_RXF_INTRINSIC_RUN_RESUME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Resume the run (by id): read the continuation word (0: a fresh
 * call), pin the Binary (use.count +1, the companion of park's
 * drop). out_continuation answers where the entry jumps to
 * (payload offset), out_count the Binary's use count after the
 * pin. Returns 0 on success; -1 when the run or the Binary does
 * not resolve. */
int pymergetic_rxf_intrinsic_run_resume(
    uint8_t *band, size_t band_len, uint64_t run_id, uint64_t binary_id,
    size_t *out_continuation, uint64_t *out_count
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::run {
static inline int resume(uint8_t *band, size_t band_len, uint64_t run_id, uint64_t binary_id,
                          size_t &out_continuation, uint64_t &out_count) {
    return pymergetic_rxf_intrinsic_run_resume(band, band_len, run_id, binary_id,
                                               &out_continuation, &out_count);
}
} /* namespace pymergetic::rxf::intrinsic::run */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_RUN_RESUME_H */
