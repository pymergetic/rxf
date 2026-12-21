/* pymergetic.rxf.intrinsic.run.release — free a volatile run
 * (foreign calls); a runner's run dies with the CPU.
 *
 * The job (docs/specs/architecture/intrinsics.md — The async
 * runner): the end of a run's life. The run is temp in both
 * senses: the lightest section and the shortest life. release
 * unlinks it from the Impl's run ring; the bytes are the
 * allocation's business (alloc.free, the same law).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_RUN_RELEASE_H
#define PYMERGETIC_RXF_INTRINSIC_RUN_RELEASE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Release the run (by id): answer its offset (the caller frees
 * the bytes through the allocation's law). Round 1 does not
 * unlink a ring (the runs of round 1 are self-closed); the
 * answer is the place. Returns 0 on success; -1 when the run
 * does not resolve. out_off answers where the run sits. */
int pymergetic_rxf_intrinsic_run_release(uint8_t *band, size_t band_len, uint64_t run_id,
                                         size_t *out_off);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::run {
static inline int release(uint8_t *band, size_t band_len, uint64_t run_id, size_t &out_off) {
    return pymergetic_rxf_intrinsic_run_release(band, band_len, run_id, &out_off);
}
} /* namespace pymergetic::rxf::intrinsic::run */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_RUN_RELEASE_H */
