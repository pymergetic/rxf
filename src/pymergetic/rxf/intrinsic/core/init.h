/* pymergetic.rxf.intrinsic.core.init — seat hand-off: resolve
 * the arch, name the binary, make the first call.
 *
 * The job (docs/specs/architecture/intrinsics.md — Object
 * doors): the last bootstrap step. A seat has unpacked the
 * image, setup made the band usable; init walks the names to the
 * floor's own Impl (docs/specs/architecture/seed.md — a seat
 * walks names from root to pymergetic.rxf.intrinsic.init), binds
 * it for the running arch (the live Impl names the binary for
 * that architecture) and pins it once — the first binary stays
 * alive for the life of the band (docs/specs/architecture/object/
 * caps/use.md). The first call itself is the machine's jump; the
 * host seats answer the bind.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_INIT_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_INIT_H

#include "pymergetic/rxf/intrinsic/core/call.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The hand-off: resolve the arch (the arch object the band
 * carries for this machine), bind pymergetic.rxf.intrinsic.init
 * live for it (the Face's current names the Impl, the Impl's
 * binary pair names the Binary), pin it once. The arch object
 * carries its own id; the seed's arch tree lives under
 * pymergetic.rxf.arch (seed.md).
 *
 * out_bind answers the bind (the impl, the binary, the entry);
 * out_pin answers the use count after the pin (1 — the seat
 * pins init once and never unpins). Returns 0 on success; -1
 * when the path does not resolve or the arch holds no binary. */
int pymergetic_rxf_intrinsic_core_init(
    uint8_t *band, size_t band_len, uint64_t arch_id,
    pymergetic_rxf_intrinsic_core_call_t *out_bind, uint64_t *out_pin
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::core {
static inline int init(uint8_t *band, size_t band_len, uint64_t arch_id, call_t &out_bind,
                       uint64_t &out_pin) {
    return pymergetic_rxf_intrinsic_core_init(band, band_len, arch_id, &out_bind, &out_pin);
}
} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_INIT_H */
