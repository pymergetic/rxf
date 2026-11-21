/* The hold words, the C++ way: the .h's doors as static methods. The namespace is
 * the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HOLD_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_HOLD_HPP

#include "hold.h"
#include "../../head.hpp"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::hold {

using status_t = head::status_t;

struct hold_t {
    /* pymergetic_rxf_object_words_hold_first: the first child of a holder, 0 for none */
    static status_t first(uint8_t *arena, uint64_t holder, uint64_t *head) {
        return static_cast<status_t>(pymergetic_rxf_object_words_hold_first(arena, holder, head));
    }

    /* pymergetic_rxf_object_words_hold_count: how many children a holder holds */
    static status_t count(uint8_t *arena, uint64_t holder, uint64_t *count) {
        return static_cast<status_t>(pymergetic_rxf_object_words_hold_count(arena, holder, count));
    }
};

} // namespace pymergetic::rxf::object::words::hold

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HOLD_HPP */
