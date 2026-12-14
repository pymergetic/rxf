/* The layout of an object: where everything lies, from the caps alone.
 *
 * An object says what it has in its caps bytes, and the law of
 * attic/docs/../attic/docs/specs/proposed/architecture/arena-bytes.md — OLD FORMAT the running
 * core still implements; live target is docs/specs/architecture/object/
 * ("The size of an object") — turns that into places:
 *
 *   prefix    byte 0, the caps bytes, the type (1, 2, 4 or 8 bytes), the name
 *             length (1), the context length (1), the payload length (1, 2, 4
 *             or 8 bytes), the weight (1); padded to 8 when words follow
 *   words     8 bytes for every set word bit, in the order of the bits
 *   context   as many words as the context length says
 *   payload   as many bytes as the payload length says
 *   name      as many bytes as the name length says
 *   the whole padded to a multiple of 8
 *
 * One reader for every object: `layout` reads the caps and the prefix of the
 * bytes it is given and fills the places. It never reads past `avail`, the
 * number of bytes it is allowed to look at, and refuses a bit pattern the
 * format does not say. Numbers are little endian whatever the host is.
 *
 * All doors are snippets (see object/__impl__.c). */
#ifndef PYMERGETIC_RXF_OBJECT_LAYOUT_H
#define PYMERGETIC_RXF_OBJECT_LAYOUT_H

#include "__init__.h"
#include "status.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- numbers ------------------------------------------------------------------------------ */

PYMERGETIC_RXF_OBJECT_SNIPPET uint64_t pymergetic_rxf_object_load(const uint8_t *at, unsigned width) {
    uint64_t value = 0;
    for (unsigned i = 0; i < width; i++) {
        value |= (uint64_t)at[i] << (8u * i);
    }
    return value;
}

PYMERGETIC_RXF_OBJECT_SNIPPET void pymergetic_rxf_object_store(uint8_t *at, unsigned width, uint64_t value) {
    for (unsigned i = 0; i < width; i++) {
        at[i] = (uint8_t)(value >> (8u * i));
    }
}

/* a width nibble is one bit of 1, 2, 4 and 8, or none: read as a number it is the width in bytes */
PYMERGETIC_RXF_OBJECT_SNIPPET int pymergetic_rxf_object_width_ok(unsigned nibble) {
    return nibble == 0 || nibble == 1 || nibble == 2 || nibble == 4 || nibble == 8;
}

/* the smallest width that holds the value: 1, 2, 4 or 8 */
PYMERGETIC_RXF_OBJECT_SNIPPET unsigned pymergetic_rxf_object_width_of(uint64_t value) {
    if (value <= 0xFFu) {
        return 1;
    }
    if (value <= 0xFFFFu) {
        return 2;
    }
    if (value <= 0xFFFFFFFFu) {
        return 4;
    }
    return 8;
}

PYMERGETIC_RXF_OBJECT_SNIPPET uint64_t pymergetic_rxf_object_pad8(uint64_t n) {
    return (n + 7u) & ~(uint64_t)7u;
}

/* ---- the words ---------------------------------------------------------------------------- */

/* The roles of the words, in the order of their bits: byte 1 first, the lowest
 * bit first, then byte 2, and so on. The number of a role is the number of its
 * bit in the word mask, so the place of a word is the number of set bits below
 * it. The roles 0 to 19 are named; the roles 20 to 61 are switched by the extension bytes of the
 * gate (words/header/caps/__init__.h) and have no name yet: a word of such a role is a word of 8 bytes that
 * every reader finds the place of, and none can say what it is. */
enum {
    pymergetic_rxf_object_word_ring_parent = 0,
    pymergetic_rxf_object_word_ring_prev = 1,
    pymergetic_rxf_object_word_ring_next = 2,
    pymergetic_rxf_object_word_identity_me = 3,
    pymergetic_rxf_object_word_identity_prev = 4,
    pymergetic_rxf_object_word_identity_next = 5,
    pymergetic_rxf_object_word_hold_head = 6,
    pymergetic_rxf_object_word_hold_count = 7,
    pymergetic_rxf_object_word_alloc_weight = 8,
    pymergetic_rxf_object_word_alloc_span = 9,
    pymergetic_rxf_object_word_alloc_prev = 10,
    pymergetic_rxf_object_word_alloc_next = 11,
    pymergetic_rxf_object_word_magic = 12,
    pymergetic_rxf_object_word_alloc_reserve = 13,
    pymergetic_rxf_object_word_version_current = 14,
    pymergetic_rxf_object_word_version_back = 15,
    pymergetic_rxf_object_word_version_prev = 16,
    pymergetic_rxf_object_word_version_next = 17,
    pymergetic_rxf_object_word_acl_allow = 18,
    pymergetic_rxf_object_word_acl_deny = 19,
    pymergetic_rxf_object_word_count = 20
};

/* The byte that switches a role, as the form numbers its bytes: 1 to 4 are caps bytes, and 6 to 12 are the
 * extension bytes 1 to 7 (the byte 5 switches no word). */
PYMERGETIC_RXF_OBJECT_SNIPPET unsigned pymergetic_rxf_object_word_byte(unsigned role) {
    if (role < 3) {
        return 1;
    }
    if (role < 8) {
        return 2;
    }
    if (role < 14) {
        return 3;
    }
    if (role < pymergetic_rxf_object_role_ext_first) {
        return 4;
    }
    return 6 + (role - pymergetic_rxf_object_role_ext_first) / 6u;
}

/* the bit in that byte */
PYMERGETIC_RXF_OBJECT_SNIPPET unsigned pymergetic_rxf_object_word_bit(unsigned role) {
    if (role < 3) {
        return 5 + role;
    }
    if (role < 6) {
        return role - 3;
    }
    if (role < 8) {
        return 4 + (role - 6);
    }
    if (role < 13) {
        return role - 8;
    }
    if (role < 14) {
        return 7; /* alloc.reserve: bit 6 of byte 3 is free */
    }
    if (role < 18) {
        return role - 14;
    }
    if (role < pymergetic_rxf_object_role_ext_first) {
        return 4 + (role - 18);
    }
    return 1 + (role - pymergetic_rxf_object_role_ext_first) % 6u;
}

/* the roles an object has: bit r of the mask is set when role r is switched on. The roles of the
 * extension bytes are the bits 21 and up, six to a byte, in the order of the bytes. */
PYMERGETIC_RXF_OBJECT_SNIPPET uint64_t pymergetic_rxf_object_words_mask(const pymergetic_rxf_object_t *object) {
    const uint64_t c1 = pymergetic_rxf_object_caps_value(object, 1);
    const uint64_t c2 = pymergetic_rxf_object_caps_value(object, 2);
    const uint64_t c3 = pymergetic_rxf_object_caps_value(object, 3);
    const uint64_t c4 = pymergetic_rxf_object_caps_value(object, 4);
    uint64_t mask = (c1 >> 5)
        | ((c2 & 0x07u) << 3) | (((c2 >> 4) & 0x03u) << 6)
        | ((c3 & 0x1Fu) << 8) | (((c3 >> 7) & 0x01u) << 13)
        | ((c4 & 0x0Fu) << 14) | (((c4 >> 4) & 0x03u) << 18);
    for (unsigned k = 1; k <= pymergetic_rxf_object_ext_max; k++) {
        const uint8_t *byte = pymergetic_rxf_object_ext_at(object, k);
        if (byte == NULL) {
            break;
        }
        mask |= (uint64_t)((*byte >> 1) & 0x3Fu) << (pymergetic_rxf_object_role_ext_first + 6u * (k - 1u));
    }
    /* the bit of alloc.weight switches a byte of the prefix, not a word of 8 bytes: it is no role of the mask */
    return mask & ~((uint64_t)1 << pymergetic_rxf_object_word_alloc_weight);
}

/* ---- the layout --------------------------------------------------------------------------- */

typedef struct {
    uint64_t type;         /* the value of the type, 0 when the object has none */
    uint64_t payload_len;  /* in bytes */
    uint64_t words_at;     /* offsets from the first byte of the object */
    uint64_t context_at;
    uint64_t payload_at;
    uint64_t name_at;
    uint64_t size;         /* the whole object, padded */
    uint64_t words_mask;   /* bit r: the role r is switched on */
    uint8_t caps_len;      /* byte 0, the caps bytes and the extension bytes */
    uint8_t type_width;
    uint8_t payload_width; /* 0: the payload length is given by the type */
    uint8_t name_len;
    uint8_t context_len;   /* in words */
    uint8_t has_payload;
    uint8_t has_name;      /* a name of length 0 is a name, no name bit is none */
    uint8_t has_context;
    uint8_t has_weight;    /* alloc.weight: one byte of the prefix, behind the payload length */
    uint8_t weight_at;     /* its place, from the first byte of the object (0 when there is none) */
    uint8_t weight;        /* 0 when there is none: an object without a weight is an object of weight 0 */
} pymergetic_rxf_object_layout_t;

typedef char pymergetic_rxf_object_layout_is_80_bytes[sizeof(pymergetic_rxf_object_layout_t) == 80 ? 1 : -1];

/* Read the layout of the object at `object`, looking at no more than `avail`
 * bytes. A status other than ok means nothing was learned, with one exception:
 * the size of a value can depend on its type (a `u8` has a payload of 1 byte and
 * says no length), and the reader of one object cannot look that up. The caller
 * gives `fixed`, the payload length the type of this object gives, or -1 when it
 * gives none. When the object needs it and it is -1, the answer is `length`, and
 * `out->type` is the type of the object, so that the caller can look its length
 * up and ask again. */
PYMERGETIC_RXF_OBJECT_SNIPPET int32_t pymergetic_rxf_object_layout(
    const pymergetic_rxf_object_t *object, uint64_t avail, int64_t fixed, pymergetic_rxf_object_layout_t *out) {
    if (object == NULL) {
        return pymergetic_rxf_object_status_gate;
    }
    if (avail < 1) {
        return pymergetic_rxf_object_status_cut; /* not even byte 0 may be looked at */
    }
    if (!pymergetic_rxf_object_exists(object)) {
        return pymergetic_rxf_object_status_gate;
    }
    const unsigned main_len = pymergetic_rxf_object_main_bytes(object);
    if (avail < main_len) {
        return pymergetic_rxf_object_status_cut;
    }
    /* the extension bytes: each has its anchor, and says whether another follows; the chain is checked
     * against the bytes that may be looked at before anything reads it */
    unsigned ext_len = 0;
    if (pymergetic_rxf_object_gate(object) & pymergetic_rxf_object_gate_ext) {
        const uint8_t *chain = (const uint8_t *)object + main_len;
        for (;;) {
            if (ext_len == pymergetic_rxf_object_ext_max) {
                return pymergetic_rxf_object_status_reserved; /* a chain longer than this build reads */
            }
            if (avail < main_len + ext_len + 1u) {
                return pymergetic_rxf_object_status_cut;
            }
            const uint8_t byte = chain[ext_len];
            if (!(byte & 1u)) {
                return pymergetic_rxf_object_status_gate; /* an extension byte has its anchor */
            }
            ext_len++;
            if (!(byte & 0x80u)) {
                break;
            }
        }
    }
    const unsigned caps_len = main_len + ext_len;
    const unsigned c1 = pymergetic_rxf_object_caps_value(object, 1);
    const unsigned c2 = pymergetic_rxf_object_caps_value(object, 2);
    const unsigned c3 = pymergetic_rxf_object_caps_value(object, 3);
    const unsigned c4 = pymergetic_rxf_object_caps_value(object, 4);
    const unsigned c5 = pymergetic_rxf_object_caps_value(object, 5);

    /* the bits that are free stay free: a reader that skipped them would read another format */
    if ((c2 & 0xC0u) || (c3 & 0x40u) || (c4 & 0xC0u) || (c5 & 0xF0u)) {
        return pymergetic_rxf_object_status_reserved;
    }
    const unsigned type_width = c1 & 0x0Fu;
    const unsigned payload_width = c5 & 0x0Fu;
    if (!pymergetic_rxf_object_width_ok(type_width) || !pymergetic_rxf_object_width_ok(payload_width)) {
        return pymergetic_rxf_object_status_width;
    }
    const unsigned has_payload = (c1 >> 4) & 1u;
    const unsigned has_name = (c2 >> 3) & 1u;
    const unsigned has_context = (c3 >> 5) & 1u;
    const unsigned has_weight = c3 & 1u; /* the bit of alloc.weight */
    if (payload_width && !has_payload) {
        return pymergetic_rxf_object_status_reserved;
    }

    const unsigned prefix_len = caps_len + type_width + has_name + has_context + payload_width + has_weight;
    if (avail < prefix_len) {
        return pymergetic_rxf_object_status_cut;
    }
    const uint8_t *bytes = (const uint8_t *)object;
    unsigned pos = caps_len;
    const uint64_t type = pymergetic_rxf_object_load(bytes + pos, type_width);
    pos += type_width;
    const unsigned name_len = has_name ? bytes[pos] : 0u;
    pos += has_name;
    const unsigned context_len = has_context ? bytes[pos] : 0u;
    pos += has_context;

    uint64_t payload_len = 0;
    const unsigned weight_at = pos + payload_width;
    if (payload_width) {
        payload_len = pymergetic_rxf_object_load(bytes + pos, payload_width);
    } else if (has_payload) {
        if (fixed < 0) {
            out->type = type;
            return pymergetic_rxf_object_status_length;
        }
        payload_len = (uint64_t)fixed;
    }
    if (payload_len > avail) {
        return pymergetic_rxf_object_status_cut; /* before the sums below could overflow */
    }

    const uint64_t words_mask = pymergetic_rxf_object_words_mask(object);
    const uint64_t words = pymergetic_rxf_object_popcount64(words_mask);
    /* the words lie on the grid of 8; an object without words keeps no grid, its context,
     * payload and name follow the prefix directly */
    const uint64_t grid = words > 0 ? pymergetic_rxf_object_pad8(prefix_len) : prefix_len;
    const uint64_t context_at = grid + 8u * words;
    const uint64_t payload_at = context_at + 8u * (uint64_t)context_len;
    const uint64_t name_at = payload_at + payload_len;
    const uint64_t size = pymergetic_rxf_object_pad8(name_at + name_len);
    if (size > avail) {
        return pymergetic_rxf_object_status_cut;
    }

    out->type = type;
    out->payload_len = payload_len;
    out->words_at = grid;
    out->context_at = context_at;
    out->payload_at = payload_at;
    out->name_at = name_at;
    out->size = size;
    out->words_mask = words_mask;
    out->caps_len = (uint8_t)caps_len;
    out->type_width = (uint8_t)type_width;
    out->payload_width = (uint8_t)payload_width;
    out->name_len = (uint8_t)name_len;
    out->context_len = (uint8_t)context_len;
    out->has_payload = (uint8_t)has_payload;
    out->has_name = (uint8_t)has_name;
    out->has_context = (uint8_t)has_context;
    out->has_weight = (uint8_t)has_weight;
    out->weight_at = (uint8_t)(has_weight ? weight_at : 0u);
    out->weight = has_weight ? bytes[weight_at] : (uint8_t)0;
    return pymergetic_rxf_object_status_ok;
}

/* the offset of the word of a role, from the first byte of the object; 0 when
 * the object has not switched the role on (no word can lie at 0: that is the gate) */
PYMERGETIC_RXF_OBJECT_SNIPPET uint64_t pymergetic_rxf_object_word_offset(
    const pymergetic_rxf_object_layout_t *layout, unsigned role) {
    if (role >= pymergetic_rxf_object_role_limit || !((layout->words_mask >> role) & 1u)) {
        return 0;
    }
    const uint64_t below = layout->words_mask & (((uint64_t)1 << role) - 1u);
    return layout->words_at + 8u * (uint64_t)pymergetic_rxf_object_popcount64(below);
}

/* the word of a role: where it lies, or NULL when the object has not switched it on */
PYMERGETIC_RXF_OBJECT_SNIPPET const uint8_t *pymergetic_rxf_object_word_at(
    const pymergetic_rxf_object_t *object, const pymergetic_rxf_object_layout_t *layout, unsigned role) {
    const uint64_t offset = pymergetic_rxf_object_word_offset(layout, role);
    return offset != 0 ? (const uint8_t *)object + offset : NULL;
}

/* the setter of a word: missing when the role is not switched on */
PYMERGETIC_RXF_OBJECT_SNIPPET int32_t pymergetic_rxf_object_word_set(
    pymergetic_rxf_object_t *object, const pymergetic_rxf_object_layout_t *layout, unsigned role,
    uint64_t value) {
    const uint64_t offset = pymergetic_rxf_object_word_offset(layout, role);
    if (offset == 0) {
        return pymergetic_rxf_object_status_missing;
    }
    pymergetic_rxf_object_store((uint8_t *)object + offset, 8, value);
    return pymergetic_rxf_object_status_ok;
}

/* the setter of the weight: missing when the object has no weight byte, invalid for a value above 255 */
PYMERGETIC_RXF_OBJECT_SNIPPET int32_t pymergetic_rxf_object_weight_set(
    pymergetic_rxf_object_t *object, const pymergetic_rxf_object_layout_t *layout, uint64_t value) {
    if (!layout->has_weight) {
        return pymergetic_rxf_object_status_missing;
    }
    if (value > 0xFFu) {
        return pymergetic_rxf_object_status_invalid;
    }
    ((uint8_t *)object)[layout->weight_at] = (uint8_t)value;
    return pymergetic_rxf_object_status_ok;
}

/* the setter of the type: the value has to fit the width the caps chose */
PYMERGETIC_RXF_OBJECT_SNIPPET int32_t pymergetic_rxf_object_type_set(
    pymergetic_rxf_object_t *object, const pymergetic_rxf_object_layout_t *layout, uint64_t value) {
    const unsigned width = layout->type_width;
    if (width == 0 || (width < 8 && (value >> (8u * width)) != 0)) {
        return pymergetic_rxf_object_status_invalid;
    }
    pymergetic_rxf_object_store((uint8_t *)object + layout->caps_len, width, value);
    return pymergetic_rxf_object_status_ok;
}

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_LAYOUT_H */
