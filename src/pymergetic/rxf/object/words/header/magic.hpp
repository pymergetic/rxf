/* The magic, the C++ way: the .h's words as an object and the .h's doors as static
 * methods - nothing more (the pairing rule). The namespace is the file's path.
 *
 * THE MAGIC IS A CAPABILITY: only where the bit is set - no kind but the root has it today. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_MAGIC_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_MAGIC_HPP

#include "magic.h"
#include "../../../id/__init__.h"
#include "../../../id/__init__.hpp"
#include <cstdint> /* the doors' numbers, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::header::magic {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE MAGIC'S WORD, as an object: the POD inherited, its field public, and the .h's
 * doors as static methods. */
struct magic_t : pymergetic_rxf_object_words_header_magic_t {
    /* pymergetic_rxf_object_words_header_magic_object: the magic the word answers, where the object has
     * the bit at all */
    static uint64_t object() {
        return pymergetic_rxf_object_words_header_magic_object();
    }

    /* pymergetic_rxf_object_words_header_magic_is: 1 when the word answers PYMERGETIC_RXF_OBJECT_WORDS_HEADER_MAGIC_OBJECT,
     * 0 when another magic or no magic word at all */
    static int is(id_t object) {
        return pymergetic_rxf_object_words_header_magic_is(static_cast<pymergetic_rxf_id_t>(object));
    }
};

} // namespace pymergetic::rxf::object::words::header::magic

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_MAGIC_HPP */
