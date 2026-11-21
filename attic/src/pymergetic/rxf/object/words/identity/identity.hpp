/* The identity words, the C++ way: the .h's doors as static methods. The namespace
 * is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_HPP

#include "identity.h"
#include "../../head.hpp"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::identity {

using status_t = head::status_t;

struct identity_t {
    /* pymergetic_rxf_object_words_identity_locate: where an id lives, and its head */
    static status_t locate(uint8_t *arena, uint64_t id, uint64_t *at, head::head_t *head) {
        return static_cast<status_t>(
            pymergetic_rxf_object_words_identity_locate(arena, id, at, head));
    }

    /* pymergetic_rxf_object_words_identity_place: where an id lives */
    static status_t place(uint8_t *arena, uint64_t id, uint64_t *at) {
        return static_cast<status_t>(pymergetic_rxf_object_words_identity_place(arena, id, at));
    }

    /* pymergetic_rxf_object_words_identity_thread: the object at `at` joins the circle */
    static status_t thread(uint8_t *arena, uint64_t at, uint64_t *id) {
        return static_cast<status_t>(pymergetic_rxf_object_words_identity_thread(arena, at, id));
    }

    /* pymergetic_rxf_object_words_identity_next: the next id in the circle */
    static status_t next(uint8_t *arena, uint64_t id, uint64_t *next) {
        return static_cast<status_t>(pymergetic_rxf_object_words_identity_next(arena, id, next));
    }

    /* pymergetic_rxf_object_words_identity_unlink: cut an object out and mark it a wreck */
    static status_t unlink(uint8_t *arena, uint64_t id) {
        return static_cast<status_t>(pymergetic_rxf_object_words_identity_unlink(arena, id));
    }
};

} // namespace pymergetic::rxf::object::words::identity

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_HPP */
