/* pymergetic.rxf.intrinsic.run — the C face of the async runner.
 *
 * The cluster (docs/specs/architecture/intrinsics.md — The async
 * runner; docs/specs/architecture/code.md — One run per CPU):
 * rxf is stackless; the run object is the exception the floor
 * needs — one persistent run per CPU, created in the temp
 * section (the lightest weight), its payload the machine stack
 * of the call it carries.
 *
 * The parking law (code.md — Parking): a long-lived run parks at
 * every async wait — it writes the continuation word (a payload
 * offset, never an absolute address), drops the pin (use.count
 * -1) and returns to the event source; unpinned, compact may
 * move it. The resume is an ordinary call: bind, pin, enter at
 * the continuation.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_RUN_PACKAGE_H
#define PYMERGETIC_RXF_INTRINSIC_RUN_PACKAGE_H

#include "pymergetic/rxf/intrinsic/core/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the run answers: where the run landed, its id, the payload
 * place (the machine stack) and the continuation word's place */
typedef struct {
    size_t run_off;        /* where band.write laid the run */
    uint64_t run_id;       /* the id minted for it */
    size_t stack_off;     /* the payload offset: the machine stack */
    size_t continuation_off; /* the continuation word's place in the payload */
} pymergetic_rxf_intrinsic_run_made_t;

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::run {
using made_t = pymergetic_rxf_intrinsic_run_made_t;
} /* namespace pymergetic::rxf::intrinsic::run */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_RUN_PACKAGE_H */
