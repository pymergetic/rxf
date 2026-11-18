/* The id, the C++ way: a strong type over the .h's word - an id is an id, never a
 * bare number. Include the .h for C, this for C++; the words do not change.
 *
 * The namespace is the path: this file lives at pymergetic/rxf/id/__init__.hpp, so
 * its type lives at pymergetic::rxf::id::id_t - the C name's segments spelled as a
 * namespace, one per folder, the typedef's name with _t. No logic lives here. */
#ifndef PYMERGETIC_RXF_ID_HPP
#define PYMERGETIC_RXF_ID_HPP

#include "__init__.h"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::id {

/* the id as a type of its own: a strong uint64_t that cannot be widened to a
 * pointer, compared against a bare number, or silently converted */
enum class id_t : uint64_t {
    none = PYMERGETIC_RXF_ID_NONE,
};

} // namespace pymergetic::rxf::id

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_ID_HPP */
