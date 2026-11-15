/* The module kind, the C++ way: the .h's caps and doors as static methods -
 * nothing more (the pairing rule). The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_MODULE_HPP
#define PYMERGETIC_RXF_OBJECT_MODULE_HPP

#include "module.h"
#include "../id/__init__.hpp"

#include <cstdint> /* uint64_t: the doors' numbers, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::object::module {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE MODULE KIND, as a type: the caps constant as a static, and the .h's
 * doors as static methods - the words are read through the ONE doors
 * (object/__init__.hpp), no struct lays them out twice. */
struct module_t {
    /* pymergetic_rxf_object_module_caps: the ONE map of the module's words */
    static constexpr pymergetic_rxf_object_words_header_cap_t caps() {
        return pymergetic_rxf_object_module_caps;
    }

    /* pymergetic_rxf_object_module_spawn: cut, mint, push - the tree grows */
    static id_t spawn(uint8_t *arena, id_t parent, id_t type, id_t name) {
        return static_cast<id_t>(pymergetic_rxf_object_module_spawn(
            arena, static_cast<pymergetic_rxf_id_t>(parent),
            static_cast<pymergetic_rxf_id_t>(type),
            static_cast<pymergetic_rxf_id_t>(name)));
    }

    /* pymergetic_rxf_object_module_member_find: the member of that name, none when absent */
    static id_t member_find(uint8_t *arena, id_t module, id_t name) {
        return static_cast<id_t>(pymergetic_rxf_object_module_member_find(
            arena, static_cast<pymergetic_rxf_id_t>(module),
            static_cast<pymergetic_rxf_id_t>(name)));
    }

    /* pymergetic_rxf_object_module_member_first: the ring's start, none when empty */
    static id_t member_first(uint8_t *arena, id_t module) {
        return static_cast<id_t>(pymergetic_rxf_object_module_member_first(
            arena, static_cast<pymergetic_rxf_id_t>(module)));
    }

    /* pymergetic_rxf_object_module_member_next: the next in ring order (the
     * first again when the round is over - the walker decides where to stop) */
    static id_t member_next(uint8_t *arena, id_t module, id_t member) {
        return static_cast<id_t>(pymergetic_rxf_object_module_member_next(
            arena, static_cast<pymergetic_rxf_id_t>(module),
            static_cast<pymergetic_rxf_id_t>(member)));
    }

    /* pymergetic_rxf_object_module_count: the cached count (the ring is the truth) */
    static uint64_t count(uint8_t *arena, id_t module) {
        return pymergetic_rxf_object_module_count(
            arena, static_cast<pymergetic_rxf_id_t>(module));
    }

    /* pymergetic_rxf_object_module_peer_next: the next node in the circle,
     * mint-order (the root when the round is over) */
    static id_t peer_next(uint8_t *arena, id_t module) {
        return static_cast<id_t>(pymergetic_rxf_object_module_peer_next(
            arena, static_cast<pymergetic_rxf_id_t>(module)));
    }
};

} // namespace pymergetic::rxf::object::module

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_MODULE_HPP */
