/* pymergetic.rxf.intrinsic.edition.make — write a new Impl into
 * the `state` section: bind, ring insert.
 *
 * The job (docs/specs/architecture/intrinsics.md — Version &
 * editions): the upgrade path's first step. A new Impl lands
 * BESIDE the old (the band's growing end), binds its Face
 * (version.impl.bind), and enters the edition ring immediately
 * before head — the newest is head → prev (version.md — Ring).
 * current stays where it was until current_move names the new
 * edition live.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_EDITION_MAKE_H
#define PYMERGETIC_RXF_INTRINSIC_EDITION_MAKE_H

#include "pymergetic/rxf/intrinsic/edition/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Write a new Impl of a Face: mint the id, write the object
 * (identity, both inherit counters — every Impl always carries
 * them, version.md —, version.impl.prev/next/bind for the ring
 * insert, and the caller's extra words), lay it on fresh space,
 * insert it into the Face's edition ring (immediately before
 * head), bump version.face.count. current does NOT move (that is
 * current_move's job).
 *
 * The Face is looked up by id through the alloc pairs; its ring
 * words are rewritten under the caller's lock (the id order —
 * the lock protocol of header.md).
 *
 * extra_words: pairs of (caps_k, bit, value) appended after the
 * edition's own words — the caller's code.source.text, code.
 * binary.count and the pair lists ride as extra words + raw
 * bytes (a later round shapes the full code Impl).
 *
 * payload (round 12 — the live bind): the Impl's payload bytes.
 * A COMPOSED function's later edition IS a step stream (flow.md:
 * the body is the Impl's payload); this door lays it the same way
 * compose.make lays the first edition's. NULL means no payload
 * (an intrinsic edition's code words come as extra words).
 *
 * pairs/pairs_bytes (round T1 — the tier: the later round that
 * shapes the full code Impl): the RAW PAIR LIST laid after the
 * last word, in bit-map.md's bit order — the binary pairs
 * (arch id, binary id) behind the include ids, then the alias
 * pairs (slot, Impl id). The COUNT words ride extra_words
 * (code.binary.count, code.alias.count) as today; the pairs
 * themselves ride here, so an edition can name its binaries the
 * hour it is laid (the promotion's native edition: the binary
 * pair points at a Binary the same call laid or is about to lay
 * — the id, never the bytes, is what the pair names). NULL/0
 * lays no pair list (every caller before the tier).
 *
 * Returns 0 on success; -1 when the Face does not resolve, its
 * ring is malformed, or the band lacks room. */
int pymergetic_rxf_intrinsic_edition_make(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t face_id,
    const uint64_t *extra_words, unsigned nextra, const uint8_t *payload, size_t payload_bytes,
    const uint8_t *pairs, size_t pairs_bytes, pymergetic_rxf_intrinsic_edition_made_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::edition {
static inline int make(uint8_t *band, size_t band_len, size_t &frontier, uint64_t face_id,
                        const uint64_t *extra_words, unsigned nextra, const uint8_t *payload,
                        size_t payload_bytes, const uint8_t *pairs, size_t pairs_bytes,
                        made_t &out) {
    return pymergetic_rxf_intrinsic_edition_make(
        band, band_len, &frontier, face_id, extra_words, nextra, payload, payload_bytes, pairs,
        pairs_bytes, &out
    );
}
} /* namespace pymergetic::rxf::intrinsic::edition */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_EDITION_MAKE_H */
