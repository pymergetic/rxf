/* The head of an object, implemented: read the prefix, lay the object out. */

#include "head.h"
#include "bootstrap.h"

#include <string.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "the band is little-endian: words are stored as they lie in memory"
#endif

#define CAPS_BYTES PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_BYTES

static uint64_t pad8(uint64_t n) {
    return (n + 7u) & ~(uint64_t)7u;
}

/* a little-endian value of `width` bytes */
static uint64_t load_le(const uint8_t *p, unsigned width) {
    uint64_t value = 0;
    for (unsigned i = 0; i < width; ++i) {
        value |= (uint64_t)p[i] << (8u * i);
    }
    return value;
}

/* one bit set, or none: 1, 2, 4, 8 give the width, 0 gives 0, the rest is -1 */
static int width_of(uint8_t nibble) {
    switch (nibble) {
    case 0x00: return 0;
    case 0x01: return 1;
    case 0x02: return 2;
    case 0x04: return 4;
    case 0x08: return 8;
    default: return -1;
    }
}

void pymergetic_rxf_object_head_layout(pymergetic_rxf_object_head_t *head) {
    head->caps_count = (uint8_t)__builtin_popcount(head->caps[0]);
    head->prefix_len = (uint8_t)(head->caps_count + head->type_width + head->has_name
                                 + head->has_context + head->payload_width);

    head->word_mask = 0;
    for (int role = 0; role < (int)pymergetic_rxf_object_words_header_word_count; ++role) {
        pymergetic_rxf_object_words_header_word_t r =
            (pymergetic_rxf_object_words_header_word_t)role;
        uint8_t byte = pymergetic_rxf_object_words_header_caps_word_byte(r);
        uint8_t bit = pymergetic_rxf_object_words_header_caps_word_bit(r);
        if (head->caps[byte] & bit) {
            head->word_mask |= (uint64_t)1 << role;
        }
    }
    head->word_count = (uint8_t)__builtin_popcountll(head->word_mask);

    uint64_t context = head->has_context ? head->context_len : 0;
    uint64_t payload = head->has_payload ? head->payload_len : 0;
    uint64_t name = head->has_name ? head->name_len : 0;
    /* words follow: the prefix is padded so that they lie on 8-byte boundaries */
    uint64_t prefix = (head->word_count + context) ? pad8(head->prefix_len)
                                                   : head->prefix_len;
    head->words_at = prefix;
    head->context_at = head->words_at + 8u * head->word_count;
    head->payload_at = head->context_at + 8u * context;
    head->name_at = head->payload_at + payload;
    head->size = pad8(head->name_at + name);
}

int32_t pymergetic_rxf_object_head_read(
    const uint8_t *at, uint64_t avail, pymergetic_rxf_object_head_t *head) {
    memset(head, 0, sizeof(*head));
    if (avail < 1) {
        return pymergetic_rxf_object_status_truncated;
    }
    if (!(at[0] & pymergetic_rxf_object_words_header_caps_0_anchor)) {
        return pymergetic_rxf_object_status_anchor;
    }

    uint64_t pos = 1;
    head->caps[0] = at[0];
    for (unsigned k = 1; k < CAPS_BYTES; ++k) {
        if (at[0] & (1u << k)) {
            if (pos >= avail) {
                return pymergetic_rxf_object_status_truncated;
            }
            head->caps[k] = at[pos++];
        }
    }
    for (unsigned k = 0; k < CAPS_BYTES; ++k) {
        if (head->caps[k] & ~pymergetic_rxf_object_words_header_caps_known_bits((uint8_t)k)) {
            return pymergetic_rxf_object_status_reserved;
        }
    }

    /* the type: one width bit, or none */
    int type_width = width_of(head->caps[1] & pymergetic_rxf_object_words_header_caps_1_type_mask);
    if (type_width < 0) {
        return pymergetic_rxf_object_status_type;
    }
    head->type_width = (uint8_t)type_width;
    if (pos + head->type_width > avail) {
        return pymergetic_rxf_object_status_truncated;
    }
    head->type = load_le(at + pos, head->type_width);
    pos += head->type_width;

    /* the lengths, in the order of the bits: name, context, payload */
    if (head->caps[2] & pymergetic_rxf_object_words_header_caps_2_name_len) {
        if (pos + 1 > avail) {
            return pymergetic_rxf_object_status_truncated;
        }
        head->has_name = 1;
        head->name_len = at[pos++];
    }
    if (head->caps[3] & pymergetic_rxf_object_words_header_caps_3_context) {
        if (pos + 1 > avail) {
            return pymergetic_rxf_object_status_truncated;
        }
        head->has_context = 1;
        head->context_len = at[pos++];
    }
    head->has_payload = (head->caps[1] & pymergetic_rxf_object_words_header_caps_1_payload) != 0;
    int payload_width = width_of(head->caps[5] & pymergetic_rxf_object_words_header_caps_5_payload_len_mask);
    if (payload_width < 0 || (payload_width > 0 && !head->has_payload)) {
        return pymergetic_rxf_object_status_payload_width;
    }
    head->payload_width = (uint8_t)payload_width;
    if (head->has_payload) {
        if (head->payload_width > 0) {
            if (pos + head->payload_width > avail) {
                return pymergetic_rxf_object_status_truncated;
            }
            head->payload_len = load_le(at + pos, head->payload_width);
            pos += head->payload_width;
        } else {
            int64_t fixed = head->type_width
                ? pymergetic_rxf_object_bootstrap_fixed_length(head->type)
                : -1;
            if (fixed < 0) {
                return pymergetic_rxf_object_status_length_unknown;
            }
            head->payload_len = (uint64_t)fixed;
        }
    }

    pymergetic_rxf_object_head_layout(head);
    if (head->size > avail) {
        return pymergetic_rxf_object_status_truncated;
    }
    return pymergetic_rxf_object_status_ok;
}

int32_t pymergetic_rxf_object_head_padding_clean(
    const uint8_t *at, const pymergetic_rxf_object_head_t *head) {
    for (uint64_t i = head->prefix_len; i < head->words_at; ++i) {
        if (at[i] != 0) {
            return pymergetic_rxf_object_status_padding;
        }
    }
    uint64_t name_end = head->name_at + (head->has_name ? head->name_len : 0);
    for (uint64_t i = name_end; i < head->size; ++i) {
        if (at[i] != 0) {
            return pymergetic_rxf_object_status_padding;
        }
    }
    return pymergetic_rxf_object_status_ok;
}

uint64_t pymergetic_rxf_object_head_word_at(
    const pymergetic_rxf_object_head_t *head,
    pymergetic_rxf_object_words_header_word_t role) {
    if ((int)role < 0 || role >= pymergetic_rxf_object_words_header_word_count) {
        return 0;
    }
    uint64_t bit = (uint64_t)1 << role;
    if (!(head->word_mask & bit)) {
        return 0;
    }
    uint64_t before = (uint64_t)__builtin_popcountll(head->word_mask & (bit - 1));
    return head->words_at + 8u * before;
}
