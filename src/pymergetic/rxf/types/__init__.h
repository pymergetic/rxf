/* pymergetic.rxf.types — the canonical types: the ABI of every call
 * border.
 *
 * The seed's type faces (docs/specs/architecture/intrinsics.md —
 * Canonical types). Every intrinsic signature speaks in them, and they
 * are the C-compatible ones, so the floor's C and the composed world
 * stay symmetric. A border passes values, not structures: at most a
 * few words in the calling convention of the arch, a pointer plus a
 * length for a range, an id for a reference.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_TYPES_PACKAGE_H
#define PYMERGETIC_RXF_TYPES_PACKAGE_H

#include <stddef.h>
#include <stdint.h>

#ifndef __cplusplus
#include <stdbool.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* bool — one byte at the border (0 or 1) */
typedef bool pymergetic_rxf_types_bool_t;

/* u8 … u64 — a value of its width, registers first */
typedef uint8_t pymergetic_rxf_types_u8_t;
typedef uint16_t pymergetic_rxf_types_u16_t;
typedef uint32_t pymergetic_rxf_types_u32_t;
typedef uint64_t pymergetic_rxf_types_u64_t;

/* i8 … i64 — the same, signed */
typedef int8_t pymergetic_rxf_types_i8_t;
typedef int16_t pymergetic_rxf_types_i16_t;
typedef int32_t pymergetic_rxf_types_i32_t;
typedef int64_t pymergetic_rxf_types_i64_t;

/* ref — an id: one word, the id of the object named */
typedef uint64_t pymergetic_rxf_types_ref_t;

/* bytes — a pointer plus a length at the border, never a structure.
 * A range is always a cursor: nothing on the floor slurps a whole
 * input (docs/specs/architecture/intrinsics.md — Streaming).
 *
 * string — bytes under the name rule
 * (docs/specs/architecture/object/addressing/identity.md).
 *
 * none — the empty return of a signature with no answer. */

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::types {
using bool_t = pymergetic_rxf_types_bool_t;
using u8_t = pymergetic_rxf_types_u8_t;
using u16_t = pymergetic_rxf_types_u16_t;
using u32_t = pymergetic_rxf_types_u32_t;
using u64_t = pymergetic_rxf_types_u64_t;
using i8_t = pymergetic_rxf_types_i8_t;
using i16_t = pymergetic_rxf_types_i16_t;
using i32_t = pymergetic_rxf_types_i32_t;
using i64_t = pymergetic_rxf_types_i64_t;
using ref_t = pymergetic_rxf_types_ref_t;
} /* namespace pymergetic::rxf::types */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_TYPES_PACKAGE_H */
