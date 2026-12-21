/* The id, the C++ way: a strong type over the .h's word - an id is an id, never a
 * bare number. Include the .h for C, this for C++; the words do not change.
 *
 * The namespace is the path: this file lives at pymergetic/rxf/ids/__init__.hpp, so
 * its type lives at pymergetic::rxf::ids::id_t - the C name's segments spelled as a
 * namespace, one per folder, the typedef's name with _t. No logic lives here. */
#ifndef PYMERGETIC_RXF_IDS_HPP
#define PYMERGETIC_RXF_IDS_HPP

#include "__init__.h"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::ids {

/* the id as a type of its own: a strong uint64_t that cannot be widened to a
 * pointer, compared against a bare number, or silently converted */
enum class id_t : uint64_t {
    none = PYMERGETIC_RXF_IDS_NONE,
};

} // namespace pymergetic::rxf::ids

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_IDS_HPP */
