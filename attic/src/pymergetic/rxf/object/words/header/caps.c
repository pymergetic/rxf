/* The caps map, implemented: the table of the word roles. */

#include "caps.h"

#include <string.h>

typedef struct {
    uint8_t byte;
    uint8_t bit;
    const char *name;
} role_info_t;

/* one row per role, in the order of the roles (and so of the words) */
static const role_info_t roles[pymergetic_rxf_object_words_header_word_count] = {
    {1, pymergetic_rxf_object_words_header_caps_1_ring_parent, "ring_parent"},
    {1, pymergetic_rxf_object_words_header_caps_1_ring_prev, "ring_prev"},
    {1, pymergetic_rxf_object_words_header_caps_1_ring_next, "ring_next"},
    {2, pymergetic_rxf_object_words_header_caps_2_identity_me, "identity_me"},
    {2, pymergetic_rxf_object_words_header_caps_2_identity_prev, "identity_prev"},
    {2, pymergetic_rxf_object_words_header_caps_2_identity_next, "identity_next"},
    {2, pymergetic_rxf_object_words_header_caps_2_hold_head, "hold_head"},
    {2, pymergetic_rxf_object_words_header_caps_2_hold_count, "hold_count"},
    {3, pymergetic_rxf_object_words_header_caps_3_alloc_weight, "alloc_weight"},
    {3, pymergetic_rxf_object_words_header_caps_3_alloc_span, "alloc_span"},
    {3, pymergetic_rxf_object_words_header_caps_3_alloc_prev, "alloc_prev"},
    {3, pymergetic_rxf_object_words_header_caps_3_alloc_next, "alloc_next"},
    {3, pymergetic_rxf_object_words_header_caps_3_magic, "magic"},
    {3, pymergetic_rxf_object_words_header_caps_3_lock, "lock"},
    {3, pymergetic_rxf_object_words_header_caps_3_alloc_reserve, "alloc_reserve"},
    {4, pymergetic_rxf_object_words_header_caps_4_version_current, "version_current"},
    {4, pymergetic_rxf_object_words_header_caps_4_version_back, "version_back"},
    {4, pymergetic_rxf_object_words_header_caps_4_version_prev, "version_prev"},
    {4, pymergetic_rxf_object_words_header_caps_4_version_next, "version_next"},
    {4, pymergetic_rxf_object_words_header_caps_4_acl_allow, "acl_allow"},
    {4, pymergetic_rxf_object_words_header_caps_4_acl_deny, "acl_deny"},
};

uint8_t pymergetic_rxf_object_words_header_caps_word_byte(
    pymergetic_rxf_object_words_header_word_t role) {
    if ((int)role < 0 || role >= pymergetic_rxf_object_words_header_word_count) {
        return 0;
    }
    return roles[role].byte;
}

uint8_t pymergetic_rxf_object_words_header_caps_word_bit(
    pymergetic_rxf_object_words_header_word_t role) {
    if ((int)role < 0 || role >= pymergetic_rxf_object_words_header_word_count) {
        return 0;
    }
    return roles[role].bit;
}

const char *pymergetic_rxf_object_words_header_caps_word_name(
    pymergetic_rxf_object_words_header_word_t role) {
    if ((int)role < 0 || role >= pymergetic_rxf_object_words_header_word_count) {
        return NULL;
    }
    return roles[role].name;
}

int32_t pymergetic_rxf_object_words_header_caps_word_from_name(
    const char *name, pymergetic_rxf_object_words_header_word_t *role) {
    for (int i = 0; i < (int)pymergetic_rxf_object_words_header_word_count; ++i) {
        if (strcmp(roles[i].name, name) == 0) {
            *role = (pymergetic_rxf_object_words_header_word_t)i;
            return 0;
        }
    }
    return -1;
}

uint8_t pymergetic_rxf_object_words_header_caps_known_bits(uint8_t byte) {
    switch (byte) {
    case 0:
        return 0xFF; /* the gate: every bit names a caps byte */
    case 1:
        return 0xFF;
    case 2:
        return 0x3F; /* bits 6 and 7 are free */
    case 3:
        return 0xFF;
    case 4:
        return 0x3F; /* bits 6 and 7 are free */
    case 5:
        return pymergetic_rxf_object_words_header_caps_5_payload_len_mask;
    default:
        return 0; /* bytes 6 and 7 are free */
    }
}
