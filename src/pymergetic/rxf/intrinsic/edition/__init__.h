/* pymergetic.rxf.intrinsic.edition — the C face of the version
 * & editions machinery.
 *
 * The cluster (docs/specs/architecture/intrinsics.md — Version &
 * editions): make, move, release. Editions are the upgrade path:
 * a new Impl is written beside the old, `current` moves when the
 * new one is live, and nothing above has to change.
 *
 * The ring law (docs/specs/architecture/object/caps/version.md —
 * Ring: newest is one step back from head): editions form a
 * closed ring, ordered oldest → newest along `next`; `head` is
 * the oldest; insert a new Impl immediately before head (classic
 * circular-list append) — the newest is always head → prev.
 * `version.face.current` is independent of that geometry: it may
 * lag until the new edition is ready; readers that follow current
 * still see the old live Impl.
 *
 * The word law: Faces carry only version.face.*, Impls carry
 * only version.impl.* — never the other way around. An Impl
 * always carries prev/next to sit in the ring and bind naming
 * which Face this edition belongs to.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_EDITION_PACKAGE_H
#define PYMERGETIC_RXF_INTRINSIC_EDITION_PACKAGE_H

#include "pymergetic/rxf/intrinsic/core/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the edition answers: where the new Impl landed and its id */
typedef struct {
    size_t impl_off;   /* where band.write laid the Impl */
    uint64_t impl_id;  /* the id minted for it */
} pymergetic_rxf_intrinsic_edition_made_t;

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::edition {
using made_t = pymergetic_rxf_intrinsic_edition_made_t;
} /* namespace pymergetic::rxf::intrinsic::edition */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_EDITION_PACKAGE_H */
