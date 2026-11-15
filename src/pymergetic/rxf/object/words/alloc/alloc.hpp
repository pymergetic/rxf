/* The allocator's words, the C++ way: the .h's words as an object and the .h's
 * doors as static methods - nothing more (the pairing rule). The namespace is the
 * file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_ALLOC_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_ALLOC_HPP

#include "alloc.h"
#include "../../../id/__init__.h"
#include "../../../id/__init__.hpp"
#include <cstdint> /* uint64_t: the words' width, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::alloc {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE ALLOCATOR'S WORDS, as an object: the POD inherited, its fields public, and
 * the .h's doors as static methods - every absence answered by its law. */
struct alloc_t : pymergetic_rxf_object_words_alloc_t {
    /* pymergetic_rxf_object_words_alloc_weight_of: the weight word; absent: low -
     * the packer resolves the class over the container */
    static uint64_t weight_of(id_t object) {
        return pymergetic_rxf_object_words_alloc_weight_of(static_cast<pymergetic_rxf_id_t>(object));
    }

    /* pymergetic_rxf_object_words_alloc_span_of: the occupied words, slack
     * included; absent: the object's own words - the caps and the payload word
     * say them */
    static uint64_t span_of(id_t object) {
        return pymergetic_rxf_object_words_alloc_span_of(static_cast<pymergetic_rxf_id_t>(object));
    }

    /* pymergetic_rxf_object_words_alloc_prev_of: the predecessor's word offset;
     * absent: packed dense - the predecessor ends where this object begins */
    static uint64_t prev_of(id_t object) {
        return pymergetic_rxf_object_words_alloc_prev_of(static_cast<pymergetic_rxf_id_t>(object));
    }

    /* pymergetic_rxf_object_words_alloc_next_of: the successor's word offset;
     * absent: packed dense - the successor begins where this object ends */
    static uint64_t next_of(id_t object) {
        return pymergetic_rxf_object_words_alloc_next_of(static_cast<pymergetic_rxf_id_t>(object));
    }
};

} // namespace pymergetic::rxf::object::words::alloc

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_ALLOC_HPP */
