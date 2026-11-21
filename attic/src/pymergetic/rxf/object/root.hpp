/* The root, the C++ way: the .h's world as an inherited type and the .h's doors as
 * static methods - nothing more. The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_ROOT_HPP
#define PYMERGETIC_RXF_OBJECT_ROOT_HPP

#include "root.h"
#include "head.hpp"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::object::root {

using status_t = head::status_t;

struct world_t : pymergetic_rxf_object_root_world_t {
    /* pymergetic_rxf_object_root_make: place the root at byte 0 of an empty arena */
    static status_t make(uint8_t *arena, uint64_t capacity, uint64_t type) {
        return static_cast<status_t>(pymergetic_rxf_object_root_make(arena, capacity, type));
    }

    /* pymergetic_rxf_object_root_world_at: the world of an arena whose root is placed */
    static status_t of(uint8_t *arena, world_t **world) {
        pymergetic_rxf_object_root_world_t *raw = nullptr;
        status_t status = static_cast<status_t>(pymergetic_rxf_object_root_world_at(arena, &raw));
        *world = static_cast<world_t *>(raw);
        return status;
    }

    /* pymergetic_rxf_object_root_mint_set: move the mint forward */
    static status_t mint_set(uint8_t *arena, uint64_t mint) {
        return static_cast<status_t>(pymergetic_rxf_object_root_mint_set(arena, mint));
    }
};

} // namespace pymergetic::rxf::object::root

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_ROOT_HPP */
