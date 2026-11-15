/* The identity words, the C++ way: the .h's words as an object and the .h's doors as static
 * methods - nothing more (the pairing rule). The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_HPP

#include "identity.h"
#include "../../../id/__init__.h" /* pymergetic_rxf_id_t: the id's C type, named here and not by transit */
#include "../../../id/__init__.hpp"

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::identity {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE IDENTITY BLOCK, as an object: the POD inherited, its fields public, and the
 * .h's doors as static methods. */
struct identity_t : pymergetic_rxf_object_words_identity_t {
    /* pymergetic_rxf_object_words_identity_type_of: the type word of the object - the block's
     * first word, answered as an id */
    static id_t type_of(uint8_t *arena, id_t handle) {
        return static_cast<id_t>(pymergetic_rxf_object_words_identity_type_of(
            arena, static_cast<pymergetic_rxf_id_t>(handle)));
    }

    /* pymergetic_rxf_object_words_identity_find: the chain from the root along next - the object's
     * own address, or none when it is not in the chain */
    static id_t find(uint8_t *arena, id_t wanted) {
        return static_cast<id_t>(pymergetic_rxf_object_words_identity_find(
            arena, static_cast<pymergetic_rxf_id_t>(wanted)));
    }

    /* pymergetic_rxf_object_words_identity_mint: thread a newborn at the chain's head behind the
     * root; the ids ARE the chain's threads */
    static id_t mint(uint8_t *arena, uint64_t at) {
        return static_cast<id_t>(pymergetic_rxf_object_words_identity_mint(arena, at));
    }

    /* pymergetic_rxf_object_words_identity_unlink: cut from the chain and smash - a stale id never
     * resolves */
    static void unlink(uint8_t *arena, id_t doomed) {
        pymergetic_rxf_object_words_identity_unlink(arena, static_cast<pymergetic_rxf_id_t>(doomed));
    }
};

} // namespace pymergetic::rxf::object::words::identity

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_HPP */
