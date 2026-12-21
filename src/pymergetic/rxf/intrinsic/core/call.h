/* pymergetic.rxf.intrinsic.core.call — the bind: name or slot →
 * Impl → binary → entry, with pin and jump.
 *
 * The job (docs/specs/architecture/intrinsics.md — Object doors;
 * docs/specs/architecture/code.md — A call runs in four steps):
 *
 *   1. Bind: resolve live (a name → Face → version.face.current
 *      → Impl) or pinned (the Impl id itself), pick the binary
 *      for the running arch from code.binary.count.
 *   2. Pin: code.use.count +1 on the Binary, before the jump.
 *   3. Jump to code.binary.entry with the stack pointer of the run.
 *   4. Unpin: code.use.count −1 on the way back.
 *
 * The host seats (C, C++, nanobind, python) bind only — no
 * machine jump happens here; the pin pair and the jump are the
 * firmware seat's half, on the run a CPU already holds. This
 * door answers the bind: the binary object and its entry.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_CALL_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_CALL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The bind answers: the Impl the call reaches, the binary for
 * the arch, and its entry word. */
typedef struct {
    uint64_t impl_id;   /* the Impl the call binds */
    uint64_t binary_id; /* the Binary for the arch */
    uint64_t arch_id;   /* the arch of the binary */
    uint64_t entry;     /* code.binary.entry of the Binary */
} pymergetic_rxf_intrinsic_core_call_t;

/* Bind live: a dotted path names the Face, version.face.current
 * names the Impl, code.binary.count holds the arch+binary pairs,
 * the pair of the wanted arch names the Binary. Returns 0 on
 * success; -1 when the path has no match, the Face carries no
 * current, the Impl holds no binary for the arch, or a step is
 * malformed. */
int pymergetic_rxf_intrinsic_core_call_live(
    const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len,
    uint64_t arch_id, pymergetic_rxf_intrinsic_core_call_t *out
);

/* Pin: code.use.count +1 on the Binary (use.md: not exclusive,
 * atomic steps; the pin comes before the jump, never between
 * resolve and jump). The caller of the jump holds the pin.
 * Returns 0 on success; -1 on a malformed object. */
int pymergetic_rxf_intrinsic_core_call_pin(
    uint8_t *band, size_t band_len, uint64_t binary_id, uint64_t *out_count
);

/* Unpin: code.use.count −1 on the Binary — the way back. */
int pymergetic_rxf_intrinsic_core_call_unpin(
    uint8_t *band, size_t band_len, uint64_t binary_id, uint64_t *out_count
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::core {
using call_t = pymergetic_rxf_intrinsic_core_call_t;

static inline int call_live(const uint8_t *band, size_t band_len, const uint8_t *path,
                            size_t path_len, uint64_t arch_id, call_t &out) {
    return pymergetic_rxf_intrinsic_core_call_live(band, band_len, path, path_len, arch_id, &out);
}
static inline int call_pin(uint8_t *band, size_t band_len, uint64_t binary_id, uint64_t &out_count) {
    return pymergetic_rxf_intrinsic_core_call_pin(band, band_len, binary_id, &out_count);
}
static inline int call_unpin(uint8_t *band, size_t band_len, uint64_t binary_id,
                             uint64_t &out_count) {
    return pymergetic_rxf_intrinsic_core_call_unpin(band, band_len, binary_id, &out_count);
}
} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_CALL_H */
