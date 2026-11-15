/* The root kind, the C++ way: the .h's caps and doors - nothing more (the
 * pairing rule). The namespace is the file's path. THE OWNING HANDLE IS
 * GONE: the root is not made, it is OPENED - there is no refs word; the
 * ring and the chain are the object's holders. */
#ifndef PYMERGETIC_RXF_OBJECT_ROOT_HPP
#define PYMERGETIC_RXF_OBJECT_ROOT_HPP

#include "root.h"
#include "../id/__init__.hpp"

#include <cstdint> /* uint64_t: the world's words, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::object::root {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE ROOT KIND, as a type: the caps constant inherited as a static, and
 * the .h's doors as static methods - the words are read through the ONE
 * doors (object/__init__.hpp), no struct lays them out twice. */
struct root_t {
    /* pymergetic_rxf_object_root_caps: the ONE map of the root's words */
    static constexpr pymergetic_rxf_object_words_header_cap_t caps() {
        return pymergetic_rxf_object_root_caps;
    }

    /* pymergetic_rxf_object_root_open: place the root object at byte 0 - the
     * superblock, the loop-of-one, the world */
    static void open(uint8_t *arena, uint64_t bytes) {
        pymergetic_rxf_object_root_open(arena, bytes);
    }

    /* pymergetic_rxf_object_root_world_at: the world, as the typed view over
     * the root's context - the ONE handle every root door reads through */
    static pymergetic_rxf_object_root_world_t *world_at(uint8_t *arena) {
        return pymergetic_rxf_object_root_world_at(arena);
    }

    /* pymergetic_rxf_object_root_limit: the band's bytes - the world's size word */
    static uint64_t limit(uint8_t *arena) {
        return pymergetic_rxf_object_root_limit(arena);
    }

    /* pymergetic_rxf_object_root_frontier: where the next newborn is carved */
    static uint64_t frontier(uint8_t *arena) {
        return pymergetic_rxf_object_root_frontier(arena);
    }

    /* pymergetic_rxf_object_root_grow: the band grew, the limit word follows */
    static void grow(uint8_t *arena, uint64_t bytes) {
        pymergetic_rxf_object_root_grow(arena, bytes);
    }

    /* pymergetic_rxf_object_root_first_child: the tree's first child, none when
     * the ring is empty */
    static id_t first_child(uint8_t *arena) {
        return static_cast<id_t>(pymergetic_rxf_object_root_first_child(arena));
    }
};

} // namespace pymergetic::rxf::object::root

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_ROOT_HPP */
