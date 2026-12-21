/* pymergetic.rxf.intrinsic.core.call — the unit.
 *
 * The header is the ABI (call.h); this unit includes it and the
 * package faces it needs: the shared header walk of core, find
 * (the name walk), lookup (the id door), the word doors. The bind
 * follows docs/specs/architecture/code.md — A call runs in four
 * steps; the host seats bind only, the jump is the firmware
 * seat's half.
 */
#include "pymergetic/rxf/intrinsic/core/call.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* The object at an offset: its layout. */
static int layout_at(const uint8_t *band, size_t band_len, size_t off,
                     pymergetic_rxf_intrinsic_core_layout_t *out) {
    if (off >= band_len) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_layout_read(band + off, out) != 0) {
        return -1;
    }
    if (off + out->total_len > band_len) {
        return -1;
    }
    return 0;
}

/* The binary for an arch from an Impl's code.binary.count pairs:
 * N pairs of (arch id, binary id) after the last word
 * (docs/specs/architecture/object/caps/bit-map.md). Returns 0
 * when found; -1 otherwise. */
static int binary_for_arch(const uint8_t *band,
                            const pymergetic_rxf_intrinsic_core_layout_t *impl, size_t impl_off,
                            uint64_t arch_id, uint64_t *out_binary_id) {
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) == 0u) {
        return -1; /* the Impl holds no binaries */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &place
        )
        != 0) {
        return -1;
    }
    uint64_t count = pymergetic_rxf_intrinsic_core_word_read(band + impl_off + place, 8u);
    /* the pairs follow the last word: words_start + words_len + the
     * pair lists that came before (include ids) — the honest walk:
     * the layout's pairs_len covers them; the binary pairs sit
     * behind the include ids. The bit order (bit-map.md): include
     * ids, then binary pairs, then alias pairs. */
    size_t before = 0u; /* bytes of pair lists before the binary pairs */
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT) != 0u) {
        if (pymergetic_rxf_intrinsic_core_word_place(
                impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT, &place
            )
            != 0) {
            return -1;
        }
        uint64_t includes = pymergetic_rxf_intrinsic_core_word_read(band + impl_off + place, 8u);
        before += 8u * (size_t)includes;
    }
    size_t pairs_at = impl->words_start + impl->words_len + before;
    for (uint64_t i = 0; i < count; ++i) {
        size_t pair = pairs_at + 16u * (size_t)i;
        if (pair + 16u > impl->total_len) {
            return -1; /* a pair past the object */
        }
        uint64_t arch = pymergetic_rxf_intrinsic_core_word_read(band + impl_off + pair, 8u);
        uint64_t bin = pymergetic_rxf_intrinsic_core_word_read(band + impl_off + pair + 8u, 8u);
        if (arch == arch_id) {
            *out_binary_id = bin;
            return 0;
        }
    }
    return -1; /* no binary for the arch */
}

int pymergetic_rxf_intrinsic_core_call_live(
    const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len,
    uint64_t arch_id, pymergetic_rxf_intrinsic_core_call_t *out
) {
    /* 1. the name resolves to the Face (find: the name walk) */
    size_t face_off = 0u;
    if (pymergetic_rxf_intrinsic_core_find(band, band_len, path, path_len, &face_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t face;
    if (layout_at(band, band_len, face_off, &face) != 0) {
        return -1;
    }

    /* 2. version.face.current names the live Impl (code.md: the
     * live bind follows a new edition) */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) == 0u) {
        return -1; /* the Face carries no current */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &face, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place
        )
        != 0) {
        return -1;
    }
    uint64_t impl_id = pymergetic_rxf_intrinsic_core_word_read(band + face_off + place, 8u);

    /* the Impl by id (lookup: the fast door) */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (layout_at(band, band_len, impl_off, &impl) != 0) {
        return -1;
    }

    /* 3. the binary for the running arch from code.binary.count */
    uint64_t binary_id = 0u;
    if (binary_for_arch(band, &impl, impl_off, arch_id, &binary_id) != 0) {
        return -1;
    }
    size_t binary_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, binary_id, &binary_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t binary;
    if (layout_at(band, band_len, binary_off, &binary) != 0) {
        return -1;
    }

    /* the entry word of the Binary (code.binary.entry) */
    uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&binary.header, 7u);
    if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY) == 0u) {
        return -1; /* the Binary carries no entry */
    }
    if (pymergetic_rxf_intrinsic_core_word_place(
            &binary, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, &place
        )
        != 0) {
        return -1;
    }
    out->impl_id = impl_id;
    out->binary_id = binary_id;
    out->arch_id = arch_id;
    out->entry = pymergetic_rxf_intrinsic_core_word_read(band + binary_off + place, 8u);
    return 0;
}

/* pin/unpin: the count word on the Binary (use.md: a code end;
 * atomic steps, never under the gate lock) */
static int count_word(uint8_t *band, size_t band_len, uint64_t binary_id, size_t *out_off,
                      pymergetic_rxf_intrinsic_core_layout_t *out_lay) {
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, binary_id, &off) != 0) {
        return -1;
    }
    if (layout_at(band, band_len, off, out_lay) != 0) {
        return -1;
    }
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&out_lay->header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) == 0u) {
        return -1; /* the Binary carries no use count */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            out_lay, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place
        )
        != 0) {
        return -1;
    }
    *out_off = off + place;
    return 0;
}

int pymergetic_rxf_intrinsic_core_call_pin(
    uint8_t *band, size_t band_len, uint64_t binary_id, uint64_t *out_count
) {
    size_t off = 0u;
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (count_word(band, band_len, binary_id, &off, &lay) != 0) {
        return -1;
    }
    uint64_t count = pymergetic_rxf_intrinsic_core_word_read(band + off, 8u);
    pymergetic_rxf_intrinsic_core_word_write(band + off, 8u, count + 1u);
    *out_count = count + 1u;
    return 0;
}

int pymergetic_rxf_intrinsic_core_call_unpin(
    uint8_t *band, size_t band_len, uint64_t binary_id, uint64_t *out_count
) {
    size_t off = 0u;
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (count_word(band, band_len, binary_id, &off, &lay) != 0) {
        return -1;
    }
    uint64_t count = pymergetic_rxf_intrinsic_core_word_read(band + off, 8u);
    if (count == 0u) {
        return -1; /* a pin that is not there is not unpinned */
    }
    pymergetic_rxf_intrinsic_core_word_write(band + off, 8u, count - 1u);
    *out_count = count - 1u;
    return 0;
}
