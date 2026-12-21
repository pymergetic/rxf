/* pymergetic.rxf.intrinsic.core.len_get — read a length (small
 * field): the 1- or 8-byte counts.
 *
 * The job (docs/specs/architecture/intrinsics.md — Object doors):
 * the length fields of an object — size, payload, trash, name —
 * each 1 byte (short) or 8 bytes (long), switched by their caps
 * bits (docs/specs/architecture/object/caps/bit-map.md). The place
 * of each field is the prefix walk.
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.intrinsic.core.len_get is
 * pymergetic_rxf_intrinsic_core_len_get; the C++ face is
 * pymergetic::rxf::intrinsic::core::len_get.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_LEN_GET_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_LEN_GET_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Which length field (the caps bit families of caps 1 and 2) */
typedef enum {
    pymergetic_rxf_intrinsic_core_len_size = 0,     /* size.short / size.long: gate to payload */
    pymergetic_rxf_intrinsic_core_len_payload = 1,  /* body.payload.short / long */
    pymergetic_rxf_intrinsic_core_len_trash = 2,   /* body.trash.short / long */
    pymergetic_rxf_intrinsic_core_len_name = 3      /* alloc.identity.name_len (1 byte) */
} pymergetic_rxf_intrinsic_core_len_which_t;

/* Read a length field of the object. Returns 0 on success; -1 when
 * the field is off (neither bit set), both bits are set, or the
 * header is malformed. */
int pymergetic_rxf_intrinsic_core_len_get(
    const uint8_t *obj,
    pymergetic_rxf_intrinsic_core_len_which_t which,
    uint64_t *out_value
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::core {
using len_which_t = pymergetic_rxf_intrinsic_core_len_which_t;
inline constexpr len_which_t len_size = pymergetic_rxf_intrinsic_core_len_size;
inline constexpr len_which_t len_payload = pymergetic_rxf_intrinsic_core_len_payload;
inline constexpr len_which_t len_trash = pymergetic_rxf_intrinsic_core_len_trash;
inline constexpr len_which_t len_name = pymergetic_rxf_intrinsic_core_len_name;

static inline int len_get(const uint8_t *obj, len_which_t which, uint64_t &out_value) {
    return pymergetic_rxf_intrinsic_core_len_get(obj, which, &out_value);
}
} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_LEN_GET_H */
