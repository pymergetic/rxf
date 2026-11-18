/* The ring, the C++ way: the .h's doors as static methods. The namespace is the
 * file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_RING_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_RING_HPP

#include "ring.h"
#include "../../head.hpp"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::ring {

using status_t = head::status_t;

struct ring_t {
    /* pymergetic_rxf_object_words_ring_push: put a child at the end of a ring */
    static status_t push(uint8_t *arena, uint64_t holder, uint64_t child) {
        return static_cast<status_t>(pymergetic_rxf_object_words_ring_push(arena, holder, child));
    }

    /* pymergetic_rxf_object_words_ring_unhook: cut a child out of its ring */
    static status_t unhook(uint8_t *arena, uint64_t child) {
        return static_cast<status_t>(pymergetic_rxf_object_words_ring_unhook(arena, child));
    }

    /* pymergetic_rxf_object_words_ring_next: the next child, the first when the round is over */
    static status_t next(uint8_t *arena, uint64_t member, uint64_t *next) {
        return static_cast<status_t>(pymergetic_rxf_object_words_ring_next(arena, member, next));
    }

    /* pymergetic_rxf_object_words_ring_find: the child of a holder with a name */
    static status_t find(uint8_t *arena, uint64_t holder, const uint8_t *name, uint64_t name_len,
                         uint64_t *member) {
        return static_cast<status_t>(
            pymergetic_rxf_object_words_ring_find(arena, holder, name, name_len, member));
    }
};

} // namespace pymergetic::rxf::object::words::ring

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_RING_HPP */
