/* pymergetic.rxf — the rust seat's bindgen input.
 *
 * The same face the C++ seats include (docs/specs/architecture/
 * module-layout.md — one tree, many spellings): the cluster
 * package faces and the leaf headers of the floor's doors.
 * bindgen reads this header as plain C and writes the FFI into
 * src/pymergetic/rxf/rs/ffi.rs (build.rs regenerates it; the
 * committed file keeps the build hermetic).
 *
 * The allowlist holds pymergetic_rxf_*: the doors, their answer
 * shapes, and the caps/gate constants of types/object.h. The
 * static-inline snippet helpers (the header walk of core, the
 * value-word helpers of flow) are C-internal — no symbol to
 * link; the rust seat reaches their answers through the doors
 * (measure, word_get, len_get, bytes_get), never a re-told walk.
 */
#include "pymergetic/rxf/types/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include "pymergetic/rxf/types/run.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/init.h"
#include "pymergetic/rxf/intrinsic/core/call.h"
#include "pymergetic/rxf/intrinsic/core/measure.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/core/len_get.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/bytes_set.h"
#include "pymergetic/rxf/intrinsic/core/make.h"

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/walk.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/band/save.h"

#include "pymergetic/rxf/intrinsic/index/__init__.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/intrinsic/index/build.h"
#include "pymergetic/rxf/intrinsic/index/chain.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/mint_pool.h"
#include "pymergetic/rxf/intrinsic/index/fill.h"
#include "pymergetic/rxf/intrinsic/index/take.h"

#include "pymergetic/rxf/intrinsic/bootstrap/__init__.h"
#include "pymergetic/rxf/intrinsic/bootstrap/pack.h"
#include "pymergetic/rxf/intrinsic/bootstrap/seat.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/bootstrap/unpack.h"

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/compile.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/lex.h"
#include "pymergetic/rxf/intrinsic/compiler/link.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/compiler/tier.h"

#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/compose.h"
#include "pymergetic/rxf/intrinsic/flow/lower.h"
#include "pymergetic/rxf/intrinsic/flow/print.h"
#include "pymergetic/rxf/intrinsic/flow/run.h"
#include "pymergetic/rxf/intrinsic/flow/step.h"
#include "pymergetic/rxf/intrinsic/flow/value.h"

#include "pymergetic/rxf/intrinsic/op/__init__.h"
#include "pymergetic/rxf/intrinsic/op/field_get.h"
#include "pymergetic/rxf/intrinsic/op/field_set.h"
#include "pymergetic/rxf/intrinsic/op/value_copy.h"
#include "pymergetic/rxf/intrinsic/op/word_add.h"
#include "pymergetic/rxf/intrinsic/op/word_div.h"
#include "pymergetic/rxf/intrinsic/op/word_eq.h"
#include "pymergetic/rxf/intrinsic/op/word_ge.h"
#include "pymergetic/rxf/intrinsic/op/word_gt.h"
#include "pymergetic/rxf/intrinsic/op/word_le.h"
#include "pymergetic/rxf/intrinsic/op/word_lt.h"
#include "pymergetic/rxf/intrinsic/op/word_mod.h"
#include "pymergetic/rxf/intrinsic/op/word_mul.h"
#include "pymergetic/rxf/intrinsic/op/word_ne.h"
#include "pymergetic/rxf/intrinsic/op/word_neg.h"
#include "pymergetic/rxf/intrinsic/op/word_not.h"
#include "pymergetic/rxf/intrinsic/op/word_sub.h"

#include "pymergetic/rxf/intrinsic/edition/__init__.h"
#include "pymergetic/rxf/intrinsic/edition/make.h"
#include "pymergetic/rxf/intrinsic/edition/move.h"
#include "pymergetic/rxf/intrinsic/edition/release.h"

#include "pymergetic/rxf/intrinsic/alloc/__init__.h"
#include "pymergetic/rxf/intrinsic/alloc/make.h"
#include "pymergetic/rxf/intrinsic/alloc/free.h"
#include "pymergetic/rxf/intrinsic/alloc/compact.h"
#include "pymergetic/rxf/intrinsic/alloc/of.h"

#include "pymergetic/rxf/intrinsic/compress/__init__.h"
#include "pymergetic/rxf/intrinsic/compress/pack.h"
#include "pymergetic/rxf/intrinsic/compress/unpack.h"
#include "pymergetic/rxf/intrinsic/compress/deflate.h"
#include "pymergetic/rxf/intrinsic/compress/inflate.h"

#include "pymergetic/rxf/intrinsic/run/__init__.h"
#include "pymergetic/rxf/intrinsic/run/make.h"
#include "pymergetic/rxf/intrinsic/run/grow.h"
#include "pymergetic/rxf/intrinsic/run/park.h"
#include "pymergetic/rxf/intrinsic/run/resume.h"
#include "pymergetic/rxf/intrinsic/run/release.h"

#include "pymergetic/rxf/intrinsic/index/drop.h"
