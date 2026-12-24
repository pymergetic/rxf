/* pymergetic.rxf.intrinsic.core.bytes_set — write a byte range:
 * the companion of bytes_get.
 *
 * The job (docs/specs/architecture/intrinsics.md — Object doors):
 * copy a cursor of bytes into a payload or a name. The same place
 * and length arithmetic as bytes_get; the caller holds the gate
 * lock (docs/specs/architecture/object/header.md — The lock
 * protocol). The payload must already have the room — make wrote
 * the length; growth is an alloc (docs/specs/architecture/code.md
 * — Growth is an alloc).
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.intrinsic.core.bytes_set is
 * pymergetic_rxf_intrinsic_core_bytes_set; the C++ face is
 * pymergetic::rxf::intrinsic::core::bytes_set.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_BYTES_SET_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_BYTES_SET_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Which byte range the write fills (the same ends as bytes_get) */
typedef enum {
    pymergetic_rxf_intrinsic_core_bytes_set_payload = 0, /* the payload range */
    pymergetic_rxf_intrinsic_core_bytes_set_name = 1     /* the name range */
} pymergetic_rxf_intrinsic_core_bytes_set_which_t;

/* Copy src (src_len bytes) into the range. The range must already
 * have the room. Returns the number of bytes written; -1 on a
 * malformed header. The caller holds the gate lock. */
int64_t pymergetic_rxf_intrinsic_core_bytes_set(
    uint8_t *obj,
    pymergetic_rxf_intrinsic_core_bytes_set_which_t which,
    const uint8_t *src,
    size_t src_len
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::core {
using bytes_set_which_t = pymergetic_rxf_intrinsic_core_bytes_set_which_t;
inline constexpr bytes_set_which_t bytes_set_payload = pymergetic_rxf_intrinsic_core_bytes_set_payload;
inline constexpr bytes_set_which_t bytes_set_name = pymergetic_rxf_intrinsic_core_bytes_set_name;

static inline int64_t bytes_set(uint8_t *obj, bytes_set_which_t which, const uint8_t *src, size_t src_len) {
    return pymergetic_rxf_intrinsic_core_bytes_set(obj, which, src, src_len);
}
} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_BYTES_SET_H */
