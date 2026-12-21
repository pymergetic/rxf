/* pymergetic.rxf.intrinsic.band — the C face of the band reader.
 *
 * The cluster (docs/specs/architecture/intrinsics.md — Band reader
 * & writer): band_open, band_walk, band_write, band_save. Stage 2
 * (docs/specs/architecture/plan.md — Build order) carries the
 * reader half: open and walk. This header holds the shapes the two
 * doors share — the opened band and the walk step — nothing else.
 * It is a helper in a header, compiled into every band unit that
 * needs it; no door is compiled from it.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_BAND_PACKAGE_H
#define PYMERGETIC_RXF_INTRINSIC_BAND_PACKAGE_H

#include "pymergetic/rxf/intrinsic/core/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The magic stamp of a valid band (docs/specs/architecture/object/
 * caps/magic.md): the word `rxf0bj!`, little endian. `open` reads
 * the root, loads this word and compares — equal: the band is a
 * band; different: it is refused. */
#define PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC 0x216A6230667872ull /* ! j b 0 f x r (LE of "rxf0bj!\0") */

/* The opened band (docs/specs/architecture/object/addressing/
 * id-index.md): the answers of band_open — where the band lives,
 * what its words say, where the root stands. Everything a reader
 * needs before it walks. */
typedef struct {
    const uint8_t *band;    /* the first byte of the band (the root's gate) */
    size_t band_len;        /* how many bytes the caller says the band has */
    size_t root_off;        /* the offset of the root: 0 — the root is the band's start */
    uint64_t world_offset;  /* band.world.offset: physical address of the first byte */
    uint64_t world_size;    /* band.world.size: size of the band in bytes */
    uint64_t world_mint;    /* band.world.mint: next fresh id */
    uint64_t world_end;     /* band.world.end: id of the last border */
    uint64_t border_weight; /* border.weight of the root: the highest */
} pymergetic_rxf_intrinsic_band_opened_t;

/* The walk step (docs/specs/architecture/intrinsics.md — band_walk):
 * one object at a time, gate, size, next — the scan under
 * everything. No index required, the frontier as its bound. */
typedef struct {
    size_t off;         /* where the object stands (the gate) */
    size_t len;         /* its size, gate to end, padded */
    uint64_t id;         /* identity.me, when the object carries it; 0 otherwise */
    int has_id;          /* 1 when the object has the identity.me word */
} pymergetic_rxf_intrinsic_band_step_t;

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::band {
using opened_t = pymergetic_rxf_intrinsic_band_opened_t;
using step_t = pymergetic_rxf_intrinsic_band_step_t;

inline constexpr uint64_t magic = PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC;
} /* namespace pymergetic::rxf::intrinsic::band */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BAND_PACKAGE_H */
