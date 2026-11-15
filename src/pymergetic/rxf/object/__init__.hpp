/* The object, the C++ way: the .h's word as an object and the .h's doors as static
 * methods - nothing more (the pairing rule). The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_HPP
#define PYMERGETIC_RXF_OBJECT_HPP

#include "__init__.h"
#include "../id/__init__.hpp"
#include "words/header/caps.h" /* pymergetic_rxf_object_words_header_cap_word_t: the cap word's C type, named here and not by transit */
#include "words/header/caps.hpp"
#include <cstdint> /* the doors' numbers, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::object {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE OBJECT, as an object: the POD inherited, its field public, and the .h's doors
 * as static methods. The header names the row of words, itself included through
 * bit 0 - the laws below count them. */
struct object_t : pymergetic_rxf_object_t {
    /* pymergetic_rxf_object_words_bytes: the set bits times 8 - the object's words,
     * the caps' own bit among them */
    static uint64_t words_bytes(words::header::caps::cap_t word) {
        return pymergetic_rxf_object_words_bytes(static_cast<pymergetic_rxf_object_words_header_cap_word_t>(word));
    }

    /* pymergetic_rxf_object_has_payload: 1 when the payload bit is set */
    static bool has_payload(words::header::caps::cap_t word) {
        return pymergetic_rxf_object_has_payload(static_cast<pymergetic_rxf_object_words_header_cap_word_t>(word)) != 0;
    }

    /* pymergetic_rxf_object_has_context: 1 when the context bit is set - the length
     * word rides among the words, the count it says may be 0 (present and empty) */
    static bool has_context(words::header::caps::cap_t word) {
        return pymergetic_rxf_object_has_context(static_cast<pymergetic_rxf_object_words_header_cap_word_t>(word)) != 0;
    }

    /* pymergetic_rxf_object_words_header_context_offset: where the context words begin - right
     * behind the caps-counted words */
    static uint64_t context_offset(words::header::caps::cap_t word) {
        return pymergetic_rxf_object_words_header_context_offset(static_cast<pymergetic_rxf_object_words_header_cap_word_t>(word));
    }

    /* pymergetic_rxf_object_words_header_context_bytes: how many bytes the context takes - the
     * OBJECT's own answer: its length word counts words, the band speaks bytes */
    static uint64_t context_bytes(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_words_header_context_bytes(object);
    }

    /* pymergetic_rxf_object_words_header_payload_bytes: how many bytes the payload takes - the
     * OBJECT's own answer: its length word counts bytes already */
    static uint64_t payload_bytes(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_words_header_payload_bytes(object);
    }

    /* pymergetic_rxf_object_words_header_payload_offset: where the payload bytes begin - the
     * context words ride between the caps-counted words and the data, so the
     * offset needs the context count the object's word says */
    static uint64_t payload_offset(words::header::caps::cap_t word, uint64_t context_words) {
        return pymergetic_rxf_object_words_header_payload_offset(static_cast<pymergetic_rxf_object_words_header_cap_word_t>(word), context_words);
    }

    /* pymergetic_rxf_object_whole_bytes: the object's whole footprint - the words,
     * the context bytes, the payload bytes added up: the number the allocator
     * carves and alloc.span says */
    static uint64_t whole_bytes(words::header::caps::cap_t word, uint64_t context_words, uint64_t payload_bytes) {
        return pymergetic_rxf_object_whole_bytes(static_cast<pymergetic_rxf_object_words_header_cap_word_t>(word), context_words, payload_bytes);
    }

    /* pymergetic_rxf_object_bytes: the object's whole footprint, read from its
     * OWN words - the one call the allocator and the packer make */
    static uint64_t bytes(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_bytes(object);
    }

    /* THE GROUP DOORS, forwarded: a group's words, reached through the
     * object's own caps - no bit, no group (the checked doors answer null). */
    static auto *magic_at(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_magic_at(object);
    }

    static auto *alloc_at(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_alloc_at(object);
    }

    static auto *identity_at(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_identity_at(object);
    }

    static auto *identity_at_or_null(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_identity_at_or_null(object);
    }

    static auto *ring_at(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_ring_at(object);
    }

    static auto *ring_at_or_null(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_ring_at_or_null(object);
    }

    static auto *hold_at(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_hold_at(object);
    }

    static auto *hold_at_or_null(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_hold_at_or_null(object);
    }

    /* pymergetic_rxf_object_context_at: the kind's own words, behind the
     * model's - the caller casts to the kind's view (the root's world) */
    static void *context_at(const pymergetic_rxf_object_t *object) {
        return pymergetic_rxf_object_context_at(object);
    }
};

} // namespace pymergetic::rxf::object

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_HPP */
