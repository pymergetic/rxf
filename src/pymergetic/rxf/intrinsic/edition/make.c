/* pymergetic.rxf.intrinsic.edition.make — the unit.
 *
 * The header is the ABI (make.h); this unit includes it and the
 * doors it calls through their headers — lookup (the id door),
 * make/write (the object lands), word_set (the ring words),
 * mint (the id frontier).
 */
#include "pymergetic/rxf/intrinsic/edition/make.h"

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/edition/__init__.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_edition_make(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t face_id,
    const uint64_t *extra_words, unsigned nextra, const uint8_t *payload, size_t payload_bytes,
    const uint8_t *pairs, size_t pairs_bytes, pymergetic_rxf_intrinsic_edition_made_t *out
) {
    /* the Face by id */
    size_t face_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, face_id, &face_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t face;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + face_off, &face) != 0) {
        return -1;
    }

    /* the ring state of the Face: head, count */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
    int has_head = (c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD) != 0;
    int has_count = (c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT) != 0;
    if (!has_head || !has_count) {
        return -1; /* the Face carries no edition ring */
    }
    uint64_t head = 0u;
    uint64_t count = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, &head
        )
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, &count
        )
        != 0) {
        return -1;
    }

    /* the new Impl's id and its ring neighbours */
    uint64_t impl_id = 0u;
    if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &impl_id) != 0) {
        return -1;
    }
    /* insert immediately before head: prev = head->prev (the old
     * newest), next = head. An empty ring (count 0): the Impl is
     * alone — prev = next = itself. */
    uint64_t prev_id = impl_id;
    uint64_t next_id = impl_id;
    if (count != 0u) {
        next_id = head;
        /* the old newest: head -> prev */
        size_t head_off = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, head, &head_off) != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_layout_t head_impl;
        if (pymergetic_rxf_intrinsic_core_layout_read(band + head_off, &head_impl) != 0) {
            return -1;
        }
        uint8_t hc4 = pymergetic_rxf_intrinsic_core_caps_get(&head_impl.header, 4u);
        if ((hc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV) == 0u) {
            return -1; /* the head Impl carries no prev */
        }
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + head_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, &prev_id
            )
            != 0) {
            return -1;
        }
    }

    /* write the Impl: identity.me, both inherit counters (the
     * law: every Impl always carries them), version.impl.prev/
     * next/bind, the caller's extra words */
    pymergetic_rxf_intrinsic_core_make_t spec;
    {
        pymergetic_rxf_intrinsic_core_make_len_t empty;
        empty.type_face = 0u;
        empty.type_impl = 0u;
        empty.face_is_set = 0u;
        empty.impl_is_set = 0u;
        empty.size_short = 0u;
        empty.size_long = 0u;
        empty.payload_short = 0u;
        empty.payload_long = 0u;
        empty.trash_short = 0u;
        empty.trash_long = 0u;
        empty.name_len_is_set = 0u;
        empty.payload = 0;
        empty.payload_bytes = 0u;
        empty.name = 0;
        empty.name_bytes = 0u;
        empty.trash_bytes = 0u;
        spec.len = empty;
    }
    unsigned w = 0u;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    spec.words[w].value = impl_id;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT;
    spec.words[w].value = 0u;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT;
    spec.words[w].value = 0u;
    ++w;
    spec.words[w].caps_k = 4u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV;
    spec.words[w].value = prev_id;
    ++w;
    spec.words[w].caps_k = 4u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT;
    spec.words[w].value = next_id;
    ++w;
    spec.words[w].caps_k = 4u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND;
    spec.words[w].value = face_id;
    ++w;
    for (unsigned i = 0; i < nextra; ++i) {
        if (w >= PYMERGETIC_RXF_INTRINSIC_CORE_MAKE_MAX_WORDS) {
            return -1;
        }
        spec.words[w].caps_k = (unsigned)(extra_words[3u * i] & 0xFFu);
        spec.words[w].bit = (uint8_t)(extra_words[3u * i + 1u] & 0xFFu);
        spec.words[w].value = extra_words[3u * i + 2u];
        ++w;
    }
    spec.nwords = w;
    /* ROUND T1 — the tier's pair list: the raw pair bytes ride
     * the spec the same way core.make lays them for a first
     * edition (the count words came as extra words; the pairs
     * themselves are bytes after the last word — bit-map.md) */
    spec.pairs = pairs;
    spec.pairs_bytes = pairs_bytes;
    /* the payload (round 12): a composed function's later edition
     * IS a step stream — lay it the way compose.make lays the
     * first edition's body */
    if (payload != 0 && payload_bytes != 0u) {
        spec.len.payload = payload;
        spec.len.payload_bytes = payload_bytes;
        if (payload_bytes < 256u) {
            spec.len.payload_short = 1u;
        } else {
            spec.len.payload_long = 1u;
        }
    }

    uint8_t obj[512];
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return -1;
    }
    if (obj_len > sizeof(obj)) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
        return -1;
    }
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(band, band_len, io_frontier, obj, obj_len, &impl_off)
        != 0) {
        return -1;
    }

    /* the ring insert: rewrite the neighbours under the caller's
     * lock (the id order, header.md). Empty ring: head moves to
     * the new Impl. */
    if (count == 0u) {
        /* the first edition: head is it, count 1 */
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, impl_id
            )
            != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u
            )
            != 0) {
            return -1;
        }
    } else {
        /* prev's next -> the new Impl */
        size_t prev_off = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, prev_id, &prev_off) != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + prev_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, impl_id
            )
            != 0) {
            return -1;
        }
        /* head's prev -> the new Impl (the newest is one step back) */
        size_t head_off2 = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, head, &head_off2) != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + head_off2, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, impl_id
            )
            != 0) {
            return -1;
        }
        /* count + 1 on the Face */
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT,
                count + 1u
            )
            != 0) {
            return -1;
        }
    }

    /* the pair: the new Impl must resolve immediately (the ring
     * insert and the caller's current_move walk through lookup).
     * The root's table gains the pair at the end — the pairs are
     * sorted by id and the mint answers rising ids (id-index.md —
     * a fresh id is larger than every other, its pair lands at
     * the end of the last table). */
    {
        pymergetic_rxf_intrinsic_core_layout_t root;
        if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
            return -1;
        }
        uint8_t rc2 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u);
        if ((rc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u) {
            return -1;
        }
        uint64_t table_count = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, &table_count
            )
            != 0) {
            return -1;
        }
        uint64_t size = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, &size
            )
            != 0) {
            return -1;
        }
        if (table_count >= size) {
            return -1; /* the table is full: a second table is a later round */
        }
        size_t pair = root.payload_off + 16u * (size_t)table_count;
        if (pair + 16u > root.total_len) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_word_write(band + pair, 8u, impl_id);
        pymergetic_rxf_intrinsic_core_word_write(band + pair + 8u, 8u, (uint64_t)impl_off);
        if (pymergetic_rxf_intrinsic_core_word_set(
                band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, table_count + 1u
            )
            != 0) {
            return -1;
        }
    }

    out->impl_off = impl_off;
    out->impl_id = impl_id;
    return 0;
}
