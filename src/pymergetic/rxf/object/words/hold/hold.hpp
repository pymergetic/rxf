/* The holder, the C++ way: the .h's words as an object and the .h's doors as static
 * methods - nothing more (the pairing rule). The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HOLD_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_HOLD_HPP

#include "hold.h"
#include "../../../id/__init__.h"
#include "../../../id/__init__.hpp"
#include <cstdint> /* the doors' numbers, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::hold {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE HOLDER'S WORDS, as an object: the POD inherited, its fields public, and the .h's
 * doors as static methods. The count is a CACHE: the ring is the truth. */
struct holder_t : pymergetic_rxf_object_words_hold_t {
    /* pymergetic_rxf_object_words_hold_first: the head, none when the ring is empty */
    static id_t first(id_t holder) {
        return static_cast<id_t>(pymergetic_rxf_object_words_hold_first_of(static_cast<pymergetic_rxf_id_t>(holder)));
    }

    /* pymergetic_rxf_object_words_hold_count_of: the cached count (the ring is the truth) */
    static uint64_t count(id_t holder) {
        return pymergetic_rxf_object_words_hold_count_of(static_cast<pymergetic_rxf_id_t>(holder));
    }
};

} // namespace pymergetic::rxf::object::words::hold

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HOLD_HPP */
