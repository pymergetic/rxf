/* pymergetic.rxf.intrinsic.run.park — write the continuation
 * word, drop the pin, return to the event source.
 *
 * The job (docs/specs/architecture/intrinsics.md — The async
 * runner; code.md — Parking): a long-lived run parks at every
 * async wait. park writes the continuation (a payload OFFSET,
 * never an absolute address — the law) and drops the use pin
 * (the companion resume re-pins). Unpinned, compact may move the
 * run; the bytes travel with the object.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_RUN_PARK_H
#define PYMERGETIC_RXF_INTRINSIC_RUN_PARK_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Park the run (by id): write the continuation offset into the
 * continuation word (payload offset 0, types/run.h) and drop the
 * pin on the Binary (use.count -1; the companion of call_pin).
 * The caller holds the run's lock. Returns 0 on success; -1
 * when the run does not resolve, the continuation sits outside
 * the payload, or the Binary carries no pin. out_count answers
 * the Binary's use count after the drop. */
int pymergetic_rxf_intrinsic_run_park(
    uint8_t *band, size_t band_len, uint64_t run_id, uint64_t binary_id, size_t continuation_off,
    uint64_t *out_count
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::run {
static inline int park(uint8_t *band, size_t band_len, uint64_t run_id, uint64_t binary_id,
                        size_t continuation_off, uint64_t &out_count) {
    return pymergetic_rxf_intrinsic_run_park(band, band_len, run_id, binary_id, continuation_off,
                                             &out_count);
}
} /* namespace pymergetic::rxf::intrinsic::run */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_RUN_PARK_H */
