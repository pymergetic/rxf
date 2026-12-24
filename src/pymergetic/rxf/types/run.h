/* pymergetic.rxf.types.run — one run: the machine stack an
 * intrinsic runs on — the exception, not the rule.
 *
 * rxf is stackless (docs/specs/architecture/code.md — rxf is
 * stackless). The run object is the exception the floor needs, not a
 * concept of the band: C cannot run without a machine stack, so an
 * intrinsic gets one run per call. A run is an instance like any
 * other — it pins `type.impl` at create, sits in the `ring.inst` of
 * that Impl, `hold.inst.head`/`count` on the Impl count the live
 * runs — and its payload carries the machine stack of this call.
 *
 * This header declares the **layout face** of a run (docs/specs/
 * architecture/plan.md — types/ has no code): the words a run carries
 * and the payload law of its stack. The object itself is written by
 * `run.make` (the `run` cluster); nothing here compiles into a
 * binary — a type Impl holds layout, no code.
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.types.run is pymergetic_rxf_types_run; the C++ face
 * is pymergetic::rxf::types::run.
 */
#ifndef PYMERGETIC_RXF_TYPES_RUN_H
#define PYMERGETIC_RXF_TYPES_RUN_H

#include "pymergetic/rxf/types/object.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The words of a run instance (docs/specs/architecture/code.md —
 * One run per call): the caps it sets and what each word says.
 *
 *   gate → caps 2 (ring.inst.prev/next) + payload
 *   type.face      → types.run (the Face)
 *   type.impl      → pinned at create (the Impl of the binary)
 *   ring.inst.prev/next → the run ring of its Impl
 *   payload       → the machine stack of this call:
 *                       sp at entry, frames grow down
 *
 * The payload law of the stack:
 *   - the continuation word rides at payload offset 0: empty means a
 *     fresh call, a payload offset means jump to the resume point
 *     (docs/specs/architecture/code.md — Parking).
 *   - no absolute pointer into the payload: C addresses its stack
 *     through the `sp` register, set at entry; what survives a park
 *     is stored as a payload offset, never as an address.
 */
#define PYMERGETIC_RXF_TYPES_RUN_CONTINUATION_OFF 0u  /* the payload offset of the continuation word (code.md — Parking) */

/* The weight of a run: temp, the lightest section (docs/specs/
 * architecture/seed.md — the band of the seed). */
#define PYMERGETIC_RXF_TYPES_RUN_WEIGHT 80u /* the run lands in the temp section: a run is per-call, the lightest */

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::types::run {
inline constexpr size_t continuation_off = PYMERGETIC_RXF_TYPES_RUN_CONTINUATION_OFF;
inline constexpr unsigned weight = PYMERGETIC_RXF_TYPES_RUN_WEIGHT;
} /* namespace pymergetic::rxf::types::run */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_TYPES_RUN_H */
