/* pymergetic.rxf.intrinsic.core.make — the unit.
 *
 * The header is the ABI (make.h); this unit includes it and the
 * package faces it needs: the shared header walk of core — the
 * writer writes what the reader derives, byte for byte.
 */
#include "pymergetic/rxf/intrinsic/core/make.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* the spec as a caps map: which caps bytes exist, which bits.
 * The map holds caps 1..8: caps 8 rides the extension byte's
 * bit 4 (EXT_BASE << 2 — header.md's chain: the first extension
 * byte names caps 6..10 on bits 2..6). */
static int spec_caps(const pymergetic_rxf_intrinsic_core_make_t *spec, uint8_t *caps,
                     uint8_t *ncaps_out) {
    for (unsigned i = 0; i < 8u; ++i) {
        caps[i] = 0u;
    }
    /* caps 1 */
    if (spec->len.face_is_set) caps[0] |= PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TYPE_FACE;
    if (spec->len.impl_is_set) caps[0] |= PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TYPE_IMPL;
    if (spec->len.size_short) caps[0] |= PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_SIZE_SHORT;
    if (spec->len.size_long) caps[0] |= PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_SIZE_LONG;
    if (spec->len.payload_short) caps[0] |= PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_PAYLOAD_SHORT;
    if (spec->len.payload_long) caps[0] |= PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_PAYLOAD_LONG;
    if (spec->len.trash_short) caps[0] |= PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TRASH_SHORT;
    if (spec->len.trash_long) caps[0] |= PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TRASH_LONG;

    /* the word bytes */
    for (size_t i = 0; i < spec->nwords; ++i) {
        unsigned k = spec->words[i].caps_k;
        if (!pymergetic_rxf_intrinsic_core_is_word_bit(k, spec->words[i].bit)) {
            return -1; /* not a word bit */
        }
        caps[k - 1u] |= spec->words[i].bit;
    }
    if (spec->len.name_len_is_set) {
        caps[1] |= PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NAME_LEN;
    }

    /* refused pairs (bit-map.md): both bits of a length pair */
    if ((spec->len.size_short && spec->len.size_long)
        || (spec->len.payload_short && spec->len.payload_long)
        || (spec->len.trash_short && spec->len.trash_long)) {
        return -1;
    }

    /* which caps bytes exist */
    *ncaps_out = 0u;
    for (unsigned k = 1; k <= 8u; ++k) {
        if (caps[k - 1u] != 0u) {
            ++*ncaps_out;
        }
    }
    return 0;
}

/* the prefix: header + small fields, unpadded */
static size_t spec_prefix_len(const pymergetic_rxf_intrinsic_core_make_t *spec, size_t header_len) {
    size_t p = header_len;
    if (spec->len.face_is_set) p += 8u;
    if (spec->len.impl_is_set) p += 8u;
    if (spec->len.size_short) p += 1u;
    if (spec->len.size_long) p += 8u;
    if (spec->len.payload_short) p += 1u;
    if (spec->len.payload_long) p += 8u;
    if (spec->len.trash_short) p += 1u;
    if (spec->len.trash_long) p += 8u;
    if (spec->len.name_len_is_set) p += 1u;
    return p;
}

int pymergetic_rxf_intrinsic_core_make_measure(
    const pymergetic_rxf_intrinsic_core_make_t *spec, size_t *out_len
) {
    uint8_t caps[8];
    uint8_t ncaps = 0u;
    if (spec_caps(spec, caps, &ncaps) != 0) {
        return -1;
    }
    /* header: gate + ext (when caps 6, 7 or 8 exist) + the caps bytes */
    int needs_ext = (caps[5] != 0u) || (caps[6] != 0u) || (caps[7] != 0u);
    size_t header_len = 1u + (size_t)ncaps + (needs_ext ? 1u : 0u);
    size_t p = spec_prefix_len(spec, header_len);
    /* words + the pad to 8 when words follow */
    size_t nwords = 0u;
    for (size_t i = 0; i < spec->nwords; ++i) {
        ++nwords;
    }
    size_t words_start = (nwords != 0u) ? pymergetic_rxf_intrinsic_core_align_up(p) : p;
    size_t total = words_start + nwords * 8u + spec->pairs_bytes
                   + spec->len.payload_bytes + spec->len.name_bytes + spec->len.trash_bytes;
    *out_len = pymergetic_rxf_intrinsic_core_align_up(total);
    return 0;
}

int pymergetic_rxf_intrinsic_core_make_write(
    const pymergetic_rxf_intrinsic_core_make_t *spec, uint8_t *dst, size_t dst_len
) {
    size_t want = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(spec, &want) != 0) {
        return -1;
    }
    if (dst_len < want) {
        return -1;
    }

    uint8_t caps[8];
    uint8_t ncaps = 0u;
    if (spec_caps(spec, caps, &ncaps) != 0) {
        return -1;
    }
    int needs_ext = (caps[5] != 0u) || (caps[6] != 0u) || (caps[7] != 0u);

    /* zero the room: the pad bytes and the trash are 0 */
    for (size_t i = 0; i < want; ++i) {
        dst[i] = 0u;
    }

    /* the gate: anchor + the caps bits of caps 1..5 + ext */
    uint8_t gate = PYMERGETIC_RXF_TYPES_OBJECT_GATE_ANCHOR;
    for (unsigned k = 1; k <= 5u; ++k) {
        if (caps[k - 1u] != 0u) {
            gate |= (uint8_t)(1u << (k + 1u)); /* gate bit k+1 names caps k */
        }
    }
    if (needs_ext) {
        gate |= PYMERGETIC_RXF_TYPES_OBJECT_GATE_EXT;
    }
    size_t at = 0u;
    pymergetic_rxf_intrinsic_core_byte_set(dst + at, gate);
    ++at;

    /* the extension byte: bit 2 names caps 6, bit 3 caps 7, bit 4
     * caps 8 (header.md's chain: bits 2–6 name caps 6..10) */
    if (needs_ext) {
        uint8_t ext = 0u;
        if (caps[5] != 0u) ext |= PYMERGETIC_RXF_TYPES_OBJECT_EXT_BASE;
        if (caps[6] != 0u) ext |= (uint8_t)(PYMERGETIC_RXF_TYPES_OBJECT_EXT_BASE << 1);
        if (caps[7] != 0u) ext |= (uint8_t)(PYMERGETIC_RXF_TYPES_OBJECT_EXT_BASE << 2);
        pymergetic_rxf_intrinsic_core_byte_set(dst + at, ext);
        ++at;
    }

    /* the caps bytes in number order */
    for (unsigned k = 1; k <= 8u; ++k) {
        if (caps[k - 1u] != 0u) {
            pymergetic_rxf_intrinsic_core_byte_set(dst + at, caps[k - 1u]);
            ++at;
        }
    }

    /* the small fields in prefix walk order */
    if (spec->len.face_is_set) {
        pymergetic_rxf_intrinsic_core_word_write(dst + at, 8u, spec->len.type_face);
        at += 8u;
    }
    if (spec->len.impl_is_set) {
        pymergetic_rxf_intrinsic_core_word_write(dst + at, 8u, spec->len.type_impl);
        at += 8u;
    }
    size_t payload_len_off = at;
    if (spec->len.size_short) {
        pymergetic_rxf_intrinsic_core_byte_set(dst + at, 0u); /* filled below */
        ++at;
    } else if (spec->len.size_long) {
        at += 8u; /* filled below */
    }
    if (spec->len.payload_short) {
        pymergetic_rxf_intrinsic_core_byte_set(dst + at, (uint8_t)spec->len.payload_bytes);
        ++at;
    } else if (spec->len.payload_long) {
        pymergetic_rxf_intrinsic_core_word_write(dst + at, 8u, (uint64_t)spec->len.payload_bytes);
        at += 8u;
    }
    if (spec->len.trash_short) {
        pymergetic_rxf_intrinsic_core_byte_set(dst + at, (uint8_t)spec->len.trash_bytes);
        ++at;
    } else if (spec->len.trash_long) {
        pymergetic_rxf_intrinsic_core_word_write(dst + at, 8u, (uint64_t)spec->len.trash_bytes);
        at += 8u;
    }
    if (spec->len.name_len_is_set) {
        pymergetic_rxf_intrinsic_core_byte_set(dst + at, (uint8_t)spec->len.name_bytes);
        ++at;
    }

    /* the pad to the words */
    size_t nwords = spec->nwords;
    size_t words_start = (nwords != 0u) ? pymergetic_rxf_intrinsic_core_align_up(at) : at;
    at = words_start;

    /* the words in bit order: caps byte 2 first, lowest bit first.
     * The spec's words list is in bit order already — write them
     * in the order the reader derives them: sort by (caps_k, bit).
     * Caps 8's words ride last (the extension chain's order). */
    for (unsigned k = 2; k <= 8u; ++k) {
        for (unsigned b = 0; b < 8u; ++b) {
            for (size_t i = 0; i < spec->nwords; ++i) {
                if (spec->words[i].caps_k == k && spec->words[i].bit == (uint8_t)(1u << b)) {
                    pymergetic_rxf_intrinsic_core_word_write(dst + at, 8u, spec->words[i].value);
                    at += 8u;
                }
            }
        }
    }

    /* the pair lists */
    for (size_t i = 0; i < spec->pairs_bytes; ++i) {
        pymergetic_rxf_intrinsic_core_byte_set(dst + at + i, spec->pairs[i]);
    }
    at += spec->pairs_bytes;

    /* the size field: gate to payload (size.md) */
    size_t payload_off = at;
    if (spec->len.size_short) {
        pymergetic_rxf_intrinsic_core_byte_set(dst + payload_len_off, (uint8_t)payload_off);
    } else if (spec->len.size_long) {
        pymergetic_rxf_intrinsic_core_word_write(dst + payload_len_off, 8u, (uint64_t)payload_off);
    }

    /* the payload, the name, the trash. A NULL payload means the
     * room only: make zeroes the bytes above, the caller fills
     * them (save writes the pairs that way). */
    if (spec->len.payload != 0) {
        for (size_t i = 0; i < spec->len.payload_bytes; ++i) {
            pymergetic_rxf_intrinsic_core_byte_set(dst + at + i, spec->len.payload[i]);
        }
    }
    at += spec->len.payload_bytes;
    for (size_t i = 0; i < spec->len.name_bytes; ++i) {
        pymergetic_rxf_intrinsic_core_byte_set(dst + at + i, spec->len.name[i]);
    }
    at += spec->len.name_bytes;
    /* trash stays 0 */
    return 0;
}
