/* Make an object, the C++ way: the .h's door as a static method. The namespace is
 * the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_MAKE_HPP
#define PYMERGETIC_RXF_OBJECT_MAKE_HPP

#include "make.h"
#include "spec.hpp"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::object::make {

using status_t = head::status_t;

struct make_t {
    /* pymergetic_rxf_object_make: place a spec in the arena and link it into the tree */
    static status_t make(uint8_t *arena, const spec::spec_t &spec, uint64_t *id) {
        return static_cast<status_t>(pymergetic_rxf_object_make(arena, &spec, id));
    }
};

} // namespace pymergetic::rxf::object::make

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_MAKE_HPP */
