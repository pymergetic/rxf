/* pymergetic.rxf.intrinsic.core.find — the name walk: a path of
 * names to the object that carries it.
 *
 * The job (docs/specs/architecture/intrinsics.md — Object doors;
 * docs/specs/architecture/object/addressing/index.md — From a
 * path to the bytes): a dotted path names an object by where it
 * hangs. The tree turns the path into an id (down by
 * tree.bag.head, sideways by tree.item.next, comparing names —
 * docs/specs/architecture/object/addressing/tree.md — Finding a
 * child by name), the id turns into an offset through the alloc
 * pairs (id-index.md).
 *
 * Names carry no dot (a path is names joined by dots) and are at
 * most 255 bytes (identity.md).
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.intrinsic.core.find is
 * pymergetic_rxf_intrinsic_core_find; the C++ face is
 * pymergetic::rxf::intrinsic::core::find.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_FIND_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_FIND_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Resolve a dotted path against the band: start at the root, down
 * by bag.head, sideways by item.next, one level per name. Returns
 * 0 on success; -1 when a name has no match, an object on the way
 * is malformed, or the band is too small for the words it names.
 * out_offset answers the band offset of the found object. */
int pymergetic_rxf_intrinsic_core_find(
    const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len,
    size_t *out_offset
);

/* ROUND P1 — THE PATH CACHE (the reader path's own remember-room,
 * in the DOOR'S RAM — the caller's stack, never the band): a
 * reader that resolves the same paths again and again (the docs
 * chapters, the viewer's graph, a lowering that binds imports by
 * name) walks the whole tree per path today. The cache remembers
 * the last N resolved paths -> the objects' band offsets, a
 * plain array in the CALLER'S frame (the same law the flow
 * runner's caches keep: STACK, never static — the seats run
 * their tests in parallel threads). PREMISE the cache stands on:
 * the tree words and the objects' places are stable while the
 * reader holds no writer lock — a path that resolved once answers
 * the same offset until a writer moves objects (band.write, the
 * saves); a caller that writes between finds empties the cache
 * (find_cache_clear) or drops it — the door never trusts a stale
 * entry across a write. Consulted BEFORE the walk; a hit answers
 * without a single tree step. */
#define PYMERGETIC_RXF_INTRINSIC_CORE_FIND_CACHE 16u

typedef struct {
    size_t path_len;  /* the remembered path's length (0: unused) */
    size_t offset;    /* the object's band offset it resolved to */
    uint8_t path[192]; /* the path bytes (the tree's own bound: LOWER_MAX_PATH's shape, 255 max — 192 covers every path this floor spells) */
} pymergetic_rxf_intrinsic_core_find_entry_t;

/* The cache's room: N entries, caller-held (zero them —
 * find_cache_init does it — then hand the same struct to every
 * find_cached call of one reading pass). */
typedef struct {
    pymergetic_rxf_intrinsic_core_find_entry_t
        entries[PYMERGETIC_RXF_INTRINSIC_CORE_FIND_CACHE]; /* the remembered paths, oldest first */
    size_t cursor; /* the round-robin hand (the oldest parts first) */
} pymergetic_rxf_intrinsic_core_find_cache_t;

/* Zero the cache (a fresh reading pass). */
void pymergetic_rxf_intrinsic_core_find_cache_init(
    pymergetic_rxf_intrinsic_core_find_cache_t *cache
);

/* The cache-aware find: the same law, the same answers, the same
 * refusals as pymergetic_rxf_intrinsic_core_find — consulted
 * through the cache first (a hit answers the remembered offset),
 * the walk fills a slot on a miss. A path past 192 bytes bypasses
 * the cache (the walk answers, nothing is remembered — the
 * honest cut, never a wrong answer). */
int pymergetic_rxf_intrinsic_core_find_cached(
    const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len,
    pymergetic_rxf_intrinsic_core_find_cache_t *cache, size_t *out_offset
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::core {
static inline int find(const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len,
                       size_t &out_offset) {
    return pymergetic_rxf_intrinsic_core_find(band, band_len, path, path_len, &out_offset);
}

using find_cache_t = pymergetic_rxf_intrinsic_core_find_cache_t;

inline constexpr size_t find_cache = PYMERGETIC_RXF_INTRINSIC_CORE_FIND_CACHE;

static inline void find_cache_init(find_cache_t &cache) {
    pymergetic_rxf_intrinsic_core_find_cache_init(&cache);
}

static inline int find_cached(const uint8_t *band, size_t band_len, const uint8_t *path,
                              size_t path_len, find_cache_t &cache, size_t &out_offset) {
    return pymergetic_rxf_intrinsic_core_find_cached(
        band, band_len, path, path_len, &cache, &out_offset
    );
}
} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_FIND_H */
