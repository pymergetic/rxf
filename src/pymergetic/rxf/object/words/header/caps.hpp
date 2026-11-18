/* The caps map, the C++ way: the word roles as a strong enum and the .h's doors as
 * static methods - nothing more. The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_HPP

#include "caps.h"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::header::caps {

/* the word roles, one enumerator per role of the .h, in the same order */
enum class word_t : int32_t {
    ring_parent = pymergetic_rxf_object_words_header_word_ring_parent,
    ring_prev = pymergetic_rxf_object_words_header_word_ring_prev,
    ring_next = pymergetic_rxf_object_words_header_word_ring_next,
    identity_me = pymergetic_rxf_object_words_header_word_identity_me,
    identity_prev = pymergetic_rxf_object_words_header_word_identity_prev,
    identity_next = pymergetic_rxf_object_words_header_word_identity_next,
    hold_head = pymergetic_rxf_object_words_header_word_hold_head,
    hold_count = pymergetic_rxf_object_words_header_word_hold_count,
    alloc_weight = pymergetic_rxf_object_words_header_word_alloc_weight,
    alloc_span = pymergetic_rxf_object_words_header_word_alloc_span,
    alloc_prev = pymergetic_rxf_object_words_header_word_alloc_prev,
    alloc_next = pymergetic_rxf_object_words_header_word_alloc_next,
    magic = pymergetic_rxf_object_words_header_word_magic,
    lock = pymergetic_rxf_object_words_header_word_lock,
    alloc_reserve = pymergetic_rxf_object_words_header_word_alloc_reserve,
    version_current = pymergetic_rxf_object_words_header_word_version_current,
    version_back = pymergetic_rxf_object_words_header_word_version_back,
    version_prev = pymergetic_rxf_object_words_header_word_version_prev,
    version_next = pymergetic_rxf_object_words_header_word_version_next,
    acl_allow = pymergetic_rxf_object_words_header_word_acl_allow,
    acl_deny = pymergetic_rxf_object_words_header_word_acl_deny,
    count = pymergetic_rxf_object_words_header_word_count,
};

struct caps_t {
    /* pymergetic_rxf_object_words_header_caps_word_byte: the caps byte of a role */
    static uint8_t word_byte(word_t role) {
        return pymergetic_rxf_object_words_header_caps_word_byte(
            static_cast<pymergetic_rxf_object_words_header_word_t>(role));
    }

    /* pymergetic_rxf_object_words_header_caps_word_bit: the bit of a role in its byte */
    static uint8_t word_bit(word_t role) {
        return pymergetic_rxf_object_words_header_caps_word_bit(
            static_cast<pymergetic_rxf_object_words_header_word_t>(role));
    }

    /* pymergetic_rxf_object_words_header_caps_word_name: the name of a role */
    static const char *word_name(word_t role) {
        return pymergetic_rxf_object_words_header_caps_word_name(
            static_cast<pymergetic_rxf_object_words_header_word_t>(role));
    }

    /* pymergetic_rxf_object_words_header_caps_known_bits: the bits of a byte that mean something */
    static uint8_t known_bits(uint8_t byte) {
        return pymergetic_rxf_object_words_header_caps_known_bits(byte);
    }
};

} // namespace pymergetic::rxf::object::words::header::caps

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_HPP */
