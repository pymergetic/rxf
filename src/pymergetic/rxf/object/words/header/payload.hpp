/* The payload word, the C++ way: the .h's word as an object and the .h's doors as
 * static methods - nothing more (the pairing rule). The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_PAYLOAD_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_PAYLOAD_HPP

#include "payload.h"
#include "../../../id/__init__.h"
#include "../../../id/__init__.hpp"
#include <cstdint> /* the doors' numbers, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::header::payload {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE PAYLOAD WORD, as an object: the POD inherited, its field public, and the .h's
 * doors as static methods. The word IS the length; the bytes follow it; 0 is a
 * legal, empty payload. */
struct payload_t : pymergetic_rxf_object_words_header_payload_t {
    /* pymergetic_rxf_object_words_header_payload_set: write the bytes and the length word with them */
    static void set(id_t object, const void *bytes, uint64_t count) {
        pymergetic_rxf_object_words_header_payload_set(static_cast<pymergetic_rxf_id_t>(object), bytes, count);
    }

    /* pymergetic_rxf_object_words_header_payload_of: the bytes behind the length word, or nullptr
     * when the object has no payload bit */
    static const void *of(id_t object) {
        return pymergetic_rxf_object_words_header_payload_of(static_cast<pymergetic_rxf_id_t>(object));
    }
};

} // namespace pymergetic::rxf::object::words::header::payload

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_PAYLOAD_HPP */
