/* The id, the C++ way: a strong type over the .h's word - an id is an id, never a
 * bare number. Include the .h for C, this for C++; the words do not change.
 *
 * THE NAMESPACE IS THE PATH: this file lives at pymergetic/rxf/id/__init__.hpp, so its
 * type lives at pymergetic::rxf::id::id_t - the C name's segments spelled as a
 * namespace, one per folder, the typedef's name with _t.
 *
 * No logic lives here (the .h is the ABI): a strong type, the none the .h spells, and
 * the .h's one operation as a method. */
#ifndef PYMERGETIC_RXF_ID_HPP
#define PYMERGETIC_RXF_ID_HPP

#include "__init__.h"
#include <cstdint> /* the doors' numbers, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::id {

/* THE ID as a type of its own: a strong uint64_t that cannot be widened to a pointer,
 * compared against a bare number, or silently converted - every id in the C++ view is
 * an id, and the none of the .h reads as none. */
enum class id_t : uint64_t {
    none = 0, /* PYMERGETIC_RXF_ID_NONE, as the .h spells it */
};

/* THE ID AS A QUESTION: the .h's one operation, as a method. */
inline id_t type_of(id_t object) {
    return static_cast<id_t>(pymergetic_rxf_id_type_of(static_cast<pymergetic_rxf_id_t>(object)));
}

} // namespace pymergetic::rxf::id

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_ID_HPP */
