/* pymergetic.rxf.intrinsic.index.chain — the unit.
 *
 * The header is the ABI (chain.h); this unit includes it and the
 * package faces it needs: the shared header walk of core, the
 * index pair reader it crosses against (chain_verify — the
 * index's own door, never a re-told walk), and the caps bits of
 * the identity words.
 *
 * THE WALK (identity.md — *Finding an id*): "it reads me, and if
 * that is not the id it wants, it steps over the object by its
 * size and reads the next one. An object's size comes from its
 * own caps, so the walk needs nothing but the band." The walk is
 * the chain's floor: slower than the circle hop, but it is the
 * law every resolver may lean on — the circle words name the
 * mint-order neighbours, the walk answers any id on any band
 * (the seed's own law: id ≠ position — an object's byte place
 * follows its section, never its id).
 *
 * THE HONEST BOUNDS: a malformed object refuses (-1); the walk
 * ends at the band's end; an id no object shows in me is not in
 * the band (identity.md's own word).
 */
#include "pymergetic/rxf/intrinsic/index/chain.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* The layout of the object at an offset, bounds-checked against
 * the band. Returns 0 on success. */
static int chain_layout_at(
    const uint8_t *band, size_t band_len, size_t off,
    pymergetic_rxf_intrinsic_core_layout_t *out
) {
    if (off >= band_len) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, off), out
        )
        != 0) {
        return -1;
    }
    if (off + out->total_len > band_len) {
        return -1;
    }
    return 0;
}

/* An object's identity.me, when it carries the word. Returns 0
 * and answers; -1 when the word is absent or malformed. */
static int chain_me(
    const uint8_t *band, size_t obj_off,
    const pymergetic_rxf_intrinsic_core_layout_t *lay, uint64_t *out_id
) {
    uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&lay->header, 2u);
    if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME) == 0u) {
        return -1; /* no me word: not an id-bearing object */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
        )
        != 0) {
        return -1;
    }
    *out_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, obj_off + place), 8u
    );
    return 0;
}

int pymergetic_rxf_intrinsic_index_chain_lookup(
    const uint8_t *band, size_t band_len, uint64_t id, size_t *out_offset
) {
    size_t off = 0u;
    while (off + 8u <= band_len) {
        /* the band's zero fill ends the walk: a 0 byte where an
         * object's gate must start is the frontier's room, never
         * an object (the no-gap law — objects lay gate-to-gate,
         * the bytes past the last object are the writer's fresh
         * space, zero by make's own hand). The walk stops there,
         * the honest end every caller's bound also names. */
        if (pymergetic_rxf_intrinsic_core_byte_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, off)
            )
            == 0u) {
            break;
        }
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (chain_layout_at(band, band_len, off, &lay) != 0) {
            return -1;
        }
        uint64_t me = 0u;
        if (chain_me(band, off, &lay, &me) == 0 && me == id) {
            *out_offset = off;
            return 0;
        }
        off += lay.total_len;
    }
    return -1; /* the id is not in the band */
}

int pymergetic_rxf_intrinsic_index_chain_verify(
    const uint8_t *band, size_t band_len, uint64_t *out_id, size_t *out_chain_off
) {
    /* walk the chain's truth (identity.me, offset by offset) and
     * cross every id against the index's own door. A mismatch is
     * the disagreement the repair heals: the chain's offset is
     * the answer the rebuilt pair must carry. */
    size_t off = 0u;
    while (off + 8u <= band_len) {
        if (pymergetic_rxf_intrinsic_core_byte_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, off)
            )
            == 0u) {
            break; /* the band's zero fill: the walk's honest end */
        }
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (chain_layout_at(band, band_len, off, &lay) != 0) {
            return -1;
        }
        uint64_t me = 0u;
        if (chain_me(band, off, &lay, &me) == 0) {
            size_t index_off = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, me, &index_off) != 0) {
                *out_id = me;
                *out_chain_off = off;
                return 1; /* the index refuses a living id */
            }
            if (index_off != off) {
                *out_id = me;
                *out_chain_off = off;
                return 1; /* the pair points elsewhere: the lie */
            }
        }
        off += lay.total_len;
    }
    return 0; /* the index and the chain agree */
}
