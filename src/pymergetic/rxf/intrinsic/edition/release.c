/* pymergetic.rxf.intrinsic.edition.release — the unit.
 *
 * The header is the ABI (release.h); this unit includes it and
 * the doors it calls — lookup, word_get/word_set, the layout
 * walk.
 */
#include "pymergetic/rxf/intrinsic/edition/release.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_edition_release(uint8_t *band, size_t band_len, uint64_t impl_id) {
    /* the Impl by id */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + impl_off, &impl) != 0) {
        return -1;
    }

    /* the laws: reverse 0 (nothing points at this edition) */
    uint8_t c3 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 3u);
    if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT) == 0u) {
        return -1; /* the Impl carries no reverse word */
    }
    uint64_t reverse = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + impl_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, &reverse
        )
        != 0) {
        return -1;
    }
    if (reverse != 0u) {
        return -1; /* someone points at this edition: refused */
    }

    /* ROUND IN — THE DERIVED RELEASE (the transaction's mirror
     * side): a releasing Impl that CARRIES bases is a derived
     * edition going away — every base's inherit.reverse.count
     * DECREMENTS first. THE TRANSACTION LAW: collect the base
     * list, verify EVERY base resolves and carries the word,
     * decrement all, THEN unhook — a base that fails mid-walk
     * undoes the decrements already written (the re-increment)
     * and refuses; the band never keeps a half release. */
    uint64_t bases_count = 0u;
    if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT) != 0u) {
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + impl_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT,
                &bases_count
            )
            != 0) {
            return -1;
        }
    }
    if (bases_count > 4u) {
        return -1; /* the cap: a foreign count refuses */
    }
    uint64_t base_impls[4];
    if (bases_count != 0u) {
        /* the inherit pairs ride FIRST in the pairs span
         * (bit-map.md's order): after the last word */
        if (impl.pairs_len < 16u * bases_count) {
            return -1; /* the pairs span is short: a corrupt lay refuses */
        }
        const uint8_t *span = band + impl_off + impl.words_start + impl.words_len;
        /* the verify pass: every base resolves and carries the
         * reverse word BEFORE any decrement writes */
        for (uint64_t bi = 0u; bi < bases_count; ++bi) {
            uint64_t bimpl = pymergetic_rxf_intrinsic_core_word_read(span + 16u * bi + 8u, 8u);
            size_t boff = 0u;
            pymergetic_rxf_intrinsic_core_layout_t blay;
            if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, bimpl, &boff) != 0) {
                return -1; /* a base that does not resolve: refused */
            }
            if (pymergetic_rxf_intrinsic_core_layout_read(band + boff, &blay) != 0) {
                return -1;
            }
            uint8_t bc3 = pymergetic_rxf_intrinsic_core_caps_get(&blay.header, 3u);
            if ((bc3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT) == 0u) {
                return -1; /* the base carries no reverse word: refused */
            }
            base_impls[bi] = bimpl;
        }
        /* the decrement pass: all of them, after every one verified */
        for (uint64_t bi = 0u; bi < bases_count; ++bi) {
            size_t boff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, base_impls[bi], &boff)
                != 0) {
                /* the undo: the decrements already written */
                for (uint64_t bj = 0u; bj < bi; ++bj) {
                    size_t uoff = 0u;
                    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, base_impls[bj], &uoff)
                        != 0) {
                        continue;
                    }
                    uint64_t rv = 0u;
                    if (pymergetic_rxf_intrinsic_core_word_get(
                            band + uoff, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, &rv
                        )
                        == 0) {
                        (void)pymergetic_rxf_intrinsic_core_word_set(
                            band + uoff, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, rv + 1u
                        );
                    }
                }
                return -1;
            }
            uint64_t rv = 0u;
            if (pymergetic_rxf_intrinsic_core_word_get(
                    band + boff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, &rv
                )
                != 0) {
                for (uint64_t bj = 0u; bj < bi; ++bj) {
                    size_t uoff = 0u;
                    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, base_impls[bj], &uoff)
                        != 0) {
                        continue;
                    }
                    uint64_t rv2 = 0u;
                    if (pymergetic_rxf_intrinsic_core_word_get(
                            band + uoff, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, &rv2
                        )
                        == 0) {
                        (void)pymergetic_rxf_intrinsic_core_word_set(
                            band + uoff, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, rv2 + 1u
                        );
                    }
                }
                return -1; /* a corrupt base mid-walk: undo, refuse */
            }
            if (rv == 0u) {
                /* THE CORRUPT GUARD: the base's reverse would go
                 * below 0 — the count does not name this derived
                 * edition (a hand-doctored band); the undo runs,
                 * the release refuses */
                for (uint64_t bj = 0u; bj < bi; ++bj) {
                    size_t uoff = 0u;
                    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, base_impls[bj], &uoff)
                        != 0) {
                        continue;
                    }
                    uint64_t rv2 = 0u;
                    if (pymergetic_rxf_intrinsic_core_word_get(
                            band + uoff, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, &rv2
                        )
                        == 0) {
                        (void)pymergetic_rxf_intrinsic_core_word_set(
                            band + uoff, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, rv2 + 1u
                        );
                    }
                }
                return -1;
            }
            if (pymergetic_rxf_intrinsic_core_word_set(
                    band + boff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT,
                    rv - 1u
                )
                != 0) {
                return -1;
            }
        }
    }

    /* the Face through the bind */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 4u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND) == 0u) {
        return -1;
    }
    uint64_t face_id = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, &face_id
        )
        != 0) {
        return -1;
    }
    size_t face_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, face_id, &face_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t face;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + face_off, &face) != 0) {
        return -1;
    }

    /* the law: not current */
    uint8_t fc4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
    if ((fc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) != 0u) {
        uint64_t current = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                &current
            )
            != 0) {
            return -1;
        }
        if (current == impl_id) {
            return -1; /* the live edition never unhooks */
        }
    }

    /* the ring words of the Impl */
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV) == 0u
        || (c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT) == 0u) {
        return -1;
    }
    uint64_t prev_id = 0u;
    uint64_t next_id = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, &prev_id
        )
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, &next_id
        )
        != 0) {
        return -1;
    }

    /* the neighbours close the ring */
    size_t prev_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, prev_id, &prev_off) != 0) {
        return -1;
    }
    size_t next_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, next_id, &next_off) != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + prev_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, next_id
        )
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + next_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, prev_id
        )
        != 0) {
        return -1;
    }

    /* the Face's count drops; head moves when it was this Impl */
    if ((fc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD) != 0u) {
        uint64_t head = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, &head
            )
            != 0) {
            return -1;
        }
        if (head == impl_id) {
            if (pymergetic_rxf_intrinsic_core_word_set(
                    band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD,
                    next_id
                )
                != 0) {
                return -1;
            }
        }
    }
    if ((fc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT) != 0u) {
        uint64_t count = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, &count
            )
            != 0) {
            return -1;
        }
        if (count == 0u) {
            return -1; /* the ring is empty: nothing to release */
        }
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT,
                count - 1u
            )
            != 0) {
            return -1;
        }
    }
    return 0;
}
