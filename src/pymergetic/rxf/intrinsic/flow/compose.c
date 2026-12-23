/* pymergetic.rxf.intrinsic.flow.compose — the unit.
 *
 * The header is the ABI (compose.h); this unit includes it and
 * the doors it calls: the mint door of index, the make and write
 * doors of core (both objects), the band writer.
 */
#include "pymergetic/rxf/intrinsic/flow/compose.h"

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* lay one object: the measure/write/write chain */
static int lay(
    uint8_t *band, size_t band_len, size_t *io_frontier,
    const pymergetic_rxf_intrinsic_core_make_t *spec, size_t *out_off
) {
    uint8_t obj[512];
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(spec, &obj_len) != 0) {
        return -1;
    }
    if (obj_len > sizeof(obj)) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(spec, obj, sizeof(obj)) != 0) {
        return -1;
    }
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(band, band_len, io_frontier, obj, obj_len, &off)
        != 0) {
        return -1; /* the room is missing */
    }
    *out_off = off;
    return 0;
}

int pymergetic_rxf_intrinsic_flow_compose_make(
    uint8_t *band, size_t band_len, size_t *io_frontier, const uint8_t *name, size_t name_len,
    const uint64_t *steps, size_t steps_words,
    pymergetic_rxf_intrinsic_flow_composed_t *out
) {
    if (name_len == 0u || name_len > 255u) {
        return -1; /* the name rides a 1-byte length */
    }
    if (steps == 0 || steps_words == 0u) {
        return -1; /* a composed function has a body */
    }

    /* the two ids */
    uint64_t face_id = 0u;
    if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &face_id) != 0) {
        return -1;
    }
    uint64_t impl_id = 0u;
    if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &impl_id) != 0) {
        return -1;
    }

    /* the empty small-fields block every make starts from */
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

    /* the Face: identity, tree link (self; the module tree hangs it
     * later — the writer's law), the name, current -> the Impl */
    pymergetic_rxf_intrinsic_core_make_t face;
    face.len = empty;
    face.len.name_len_is_set = 1u;
    face.len.name = name;
    face.len.name_bytes = name_len;
    face.words[0].caps_k = 2u;
    face.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    face.words[0].value = face_id;
    face.words[1].caps_k = 3u;
    face.words[1].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
    face.words[1].value = face_id;
    face.words[2].caps_k = 4u;
    face.words[2].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT;
    face.words[2].value = impl_id;
    /* the edition ring (round 14 — the live-bind law): head names
     * the live edition, count 1; a later edition.make inserts
     * before head, current_move swings the live bind */
    face.words[3].caps_k = 4u;
    face.words[3].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD;
    face.words[3].value = impl_id;
    face.words[4].caps_k = 4u;
    face.words[4].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT;
    face.words[4].value = 1u;
    face.nwords = 5u;
    face.pairs = 0;
    face.pairs_bytes = 0u;
    size_t face_off = 0u;
    if (lay(band, band_len, io_frontier, &face, &face_off) != 0) {
        return -1;
    }

    /* the Impl: identity, the bind back to the Face, the ring
     * self-closed (the edition ring hangs it later — the same law
     * compiler.link round 4 followed), the steps as payload */
    pymergetic_rxf_intrinsic_core_make_t impl;
    impl.len = empty;
    const uint8_t *step_bytes = (const uint8_t *)steps;
    impl.len.payload = step_bytes;
    impl.len.payload_bytes = steps_words * 8u;
    if (impl.len.payload_bytes < 256u) {
        impl.len.payload_short = 1u;
    } else {
        impl.len.payload_long = 1u;
    }
    impl.words[0].caps_k = 2u;
    impl.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    impl.words[0].value = impl_id;
    impl.words[1].caps_k = 4u;
    impl.words[1].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND;
    impl.words[1].value = face_id;
    impl.words[2].caps_k = 4u;
    impl.words[2].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV;
    impl.words[2].value = impl_id;
    impl.words[3].caps_k = 4u;
    impl.words[3].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT;
    impl.words[3].value = impl_id;
    /* ROUND T1 — THE HEAT WORD: code.use.count rides the composed
     * Impl from its first hour (the tier's heat signal — the
     * runner counts a run of this body the way it pins a Binary;
     * use.md: only what runs can be held by runners). A word
     * from the start keeps every composed body promotable. */
    impl.words[4].caps_k = 7u;
    impl.words[4].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT;
    impl.words[4].value = 0u;
    impl.nwords = 5u;
    impl.pairs = 0;
    impl.pairs_bytes = 0u;
    size_t impl_off = 0u;
    if (lay(band, band_len, io_frontier, &impl, &impl_off) != 0) {
        return -1;
    }

    out->face_id = face_id;
    out->face_off = face_off;
    out->impl_id = impl_id;
    out->impl_off = impl_off;
    return 0;
}
