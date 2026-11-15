/* The object's context, the C++ way: the .h's word as an object and
 * the .h's doors as static methods - nothing more (the pairing rule). The
 * namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_CONTEXT_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_CONTEXT_HPP

#include "context.h"
#include "../../../id/__init__.h"
#include "../../../id/__init__.hpp"
#include <cstdint> /* uint64_t: the word's width, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::header::context {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE CONTEXT'S WORD, as an object: the POD inherited, its field
 * public, and the .h's door as a static method. */
struct context_t : pymergetic_rxf_object_words_header_context_t {
    /* pymergetic_rxf_object_words_header_context_of: the context's
     * word count, 0 when no bit */
    static uint64_t of(id_t object) {
        return pymergetic_rxf_object_words_header_context_of(static_cast<pymergetic_rxf_id_t>(object));
    }
};

} // namespace pymergetic::rxf::object::words::header::context

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_CONTEXT_HPP */
