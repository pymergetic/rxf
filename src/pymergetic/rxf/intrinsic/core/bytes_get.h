/* pymergetic.rxf.intrinsic.core.bytes_get — read a byte range of
 * an object (payload, name).
 *
 * The job (docs/specs/architecture/intrinsics.md — Object doors):
 * a cursor over a byte range of an object. The range is the
 * payload or the name; the length comes from the length fields
 * (len_get), the place from the walk. This is the streaming read:
 * bytes in as a pointer plus a length, a cursor out — nothing on
 * the floor slurps a whole input (docs/specs/architecture/
 * intrinsics.md — Streaming).
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.intrinsic.core.bytes_get is
 * pymergetic_rxf_intrinsic_core_bytes_get; the C++ face is
 * pymergetic::rxf::intrinsic::core::bytes_get.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_BYTES_GET_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_BYTES_GET_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Which byte range (the end parts of the object) */
typedef enum {
    pymergetic_rxf_intrinsic_core_bytes_payload = 0, /* the payload */
    pymergetic_rxf_intrinsic_core_bytes_name = 1     /* the name (identity.name_len) */
} pymergetic_rxf_intrinsic_core_bytes_which_t;

/* Copy at most dst_len bytes of the range into dst. Returns the
 * number of bytes copied; -1 on a malformed header. A range that
 * is off has length 0: the answer is 0, not an error. */
int64_t pymergetic_rxf_intrinsic_core_bytes_get(
    const uint8_t *obj,
    pymergetic_rxf_intrinsic_core_bytes_which_t which,
    uint8_t *dst,
    size_t dst_len
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::core {
using bytes_which_t = pymergetic_rxf_intrinsic_core_bytes_which_t;
inline constexpr bytes_which_t bytes_payload = pymergetic_rxf_intrinsic_core_bytes_payload;
inline constexpr bytes_which_t bytes_name = pymergetic_rxf_intrinsic_core_bytes_name;

static inline int64_t bytes_get(const uint8_t *obj, bytes_which_t which, uint8_t *dst, size_t dst_len) {
    return pymergetic_rxf_intrinsic_core_bytes_get(obj, which, dst, dst_len);
}
} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_BYTES_GET_H */
