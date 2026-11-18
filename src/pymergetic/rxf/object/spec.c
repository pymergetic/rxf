/* The spec of an object, implemented: plan it, write it. */

#include "spec.h"
#include "bootstrap.h"

#include <string.h>

#define WORD_COUNT ((int)pymergetic_rxf_object_words_header_word_count)

/* the smallest width in bytes that holds the value: 1, 2, 4 or 8 */
static uint8_t width_for(uint64_t value) {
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

/* the caps bit that says a width of 1, 2, 4 or 8 bytes in the type nibble */
static uint8_t type_bit(uint8_t width) {
    return width; /* the nibble read as a number is the width */
}

static void store_le(uint8_t *p, unsigned width, uint64_t value) {
    for (unsigned i = 0; i < width; ++i) {
        p[i] = (uint8_t)(value >> (8u * i));
    }
}

void pymergetic_rxf_object_spec_init(pymergetic_rxf_object_spec_t *spec) {
    memset(spec, 0, sizeof(*spec));
}

int32_t pymergetic_rxf_object_spec_word(
    pymergetic_rxf_object_spec_t *spec,
    pymergetic_rxf_object_words_header_word_t role, uint64_t value) {
    if ((int)role < 0 || (int)role >= WORD_COUNT) {
        return pymergetic_rxf_object_status_invalid;
    }
    spec->word_mask |= (uint64_t)1 << (int)role;
    spec->word[role] = value;
    return pymergetic_rxf_object_status_ok;
}

int32_t pymergetic_rxf_object_spec_plan(
    const pymergetic_rxf_object_spec_t *spec, pymergetic_rxf_object_head_t *head) {
    memset(head, 0, sizeof(*head));

    if (spec->word_mask >> WORD_COUNT) {
        return pymergetic_rxf_object_status_invalid;
    }
    for (int role = 0; role < WORD_COUNT; ++role) {
        if (spec->word_mask & ((uint64_t)1 << role)) {
            pymergetic_rxf_object_words_header_word_t r =
                (pymergetic_rxf_object_words_header_word_t)role;
            head->caps[pymergetic_rxf_object_words_header_caps_word_byte(r)] |=
                pymergetic_rxf_object_words_header_caps_word_bit(r);
        }
    }

    if (spec->has_type) {
        head->type_width = width_for(spec->type);
        head->type = spec->type;
        head->caps[1] |= type_bit(head->type_width);
    }
    if (spec->has_name) {
        if (spec->name_len > 0xFFu || (spec->name_len > 0 && spec->name == NULL)) {
            return pymergetic_rxf_object_status_invalid;
        }
        head->has_name = 1;
        head->name_len = (uint8_t)spec->name_len;
        head->caps[2] |= pymergetic_rxf_object_words_header_caps_2_name_len;
    }
    if (spec->has_context) {
        if (spec->context_words > 0xFFu || (spec->context_words > 0 && spec->context == NULL)) {
            return pymergetic_rxf_object_status_invalid;
        }
        head->has_context = 1;
        head->context_len = (uint8_t)spec->context_words;
        head->caps[3] |= pymergetic_rxf_object_words_header_caps_3_context;
    }
    if (spec->has_payload) {
        if (spec->payload_len > 0 && spec->payload == NULL) {
            return pymergetic_rxf_object_status_invalid;
        }
        head->has_payload = 1;
        head->payload_len = spec->payload_len;
        head->caps[1] |= pymergetic_rxf_object_words_header_caps_1_payload;
        if (spec->payload_by_type) {
            int64_t fixed = spec->has_type
                ? pymergetic_rxf_object_bootstrap_fixed_length(spec->type)
                : -1;
            if (fixed < 0) {
                return pymergetic_rxf_object_status_length_unknown;
            }
            if ((uint64_t)fixed != spec->payload_len) {
                return pymergetic_rxf_object_status_invalid;
            }
        } else {
            head->payload_width = width_for(spec->payload_len);
            head->caps[5] |= head->payload_width; /* the nibble read as a number */
        }
    } else if (spec->payload_by_type || spec->payload_len != 0) {
        return pymergetic_rxf_object_status_invalid;
    }

    /* the gate: byte 0 stands for the caps bytes that carry a bit */
    head->caps[0] = pymergetic_rxf_object_words_header_caps_0_anchor;
    for (unsigned k = 1; k < PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_BYTES; ++k) {
        if (head->caps[k]) {
            head->caps[0] |= (uint8_t)(1u << k);
        }
    }
    pymergetic_rxf_object_head_layout(head);
    return pymergetic_rxf_object_status_ok;
}

int64_t pymergetic_rxf_object_spec_write(
    uint8_t *at, uint64_t avail, const pymergetic_rxf_object_spec_t *spec,
    pymergetic_rxf_object_head_t *head) {
    int32_t status = pymergetic_rxf_object_spec_plan(spec, head);
    if (status != pymergetic_rxf_object_status_ok) {
        return -(int64_t)status;
    }
    if (head->size > avail) {
        return -(int64_t)pymergetic_rxf_object_status_no_space;
    }
    memset(at, 0, head->size);

    /* the prefix: the caps bytes, the type, the lengths */
    uint64_t pos = 0;
    at[pos++] = head->caps[0];
    for (unsigned k = 1; k < PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_BYTES; ++k) {
        if (head->caps[0] & (1u << k)) {
            at[pos++] = head->caps[k];
        }
    }
    store_le(at + pos, head->type_width, head->type);
    pos += head->type_width;
    if (head->has_name) {
        at[pos++] = head->name_len;
    }
    if (head->has_context) {
        at[pos++] = head->context_len;
    }
    if (head->has_payload && head->payload_width) {
        store_le(at + pos, head->payload_width, head->payload_len);
        pos += head->payload_width;
    }

    /* the words, in the order of the roles */
    for (int role = 0; role < WORD_COUNT; ++role) {
        if (spec->word_mask & ((uint64_t)1 << role)) {
            uint64_t where = pymergetic_rxf_object_head_word_at(
                head, (pymergetic_rxf_object_words_header_word_t)role);
            memcpy(at + where, &spec->word[role], sizeof(uint64_t));
        }
    }
    if (head->has_context && head->context_len) {
        memcpy(at + head->context_at, spec->context, 8u * head->context_len);
    }
    if (head->has_payload && head->payload_len) {
        memcpy(at + head->payload_at, spec->payload, head->payload_len);
    }
    if (head->has_name && head->name_len) {
        memcpy(at + head->name_at, spec->name, head->name_len);
    }
    return (int64_t)head->size;
}
