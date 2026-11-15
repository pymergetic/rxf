/* The lock, the C++ way: the .h's words as an object and the .h's doors as static
 * methods - nothing more (the pairing rule). The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_LOCK_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_LOCK_HPP

#include "lock.h"
#include "../../../id/__init__.h"
#include "../../../id/__init__.hpp"

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::header::lock {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE LOCK'S WORD, as an object: the POD inherited, its field public, and the .h's
 * doors as static methods. Taken as the action reaches the objects it writes; one
 * who would break the order is only TRIED - on failure the caller releases and
 * retries; nothing waits in a cycle, so there is no deadlock. */
struct lock_t : pymergetic_rxf_object_words_header_lock_t {
    /* pymergetic_rxf_object_words_header_lock_take: 1 taken, 0 busy (release what you hold and retry) */
    static int take(id_t object) {
        return pymergetic_rxf_object_words_header_lock_take(static_cast<pymergetic_rxf_id_t>(object));
    }

    /* pymergetic_rxf_object_words_header_lock_release: let it go */
    static void release(id_t object) {
        pymergetic_rxf_object_words_header_lock_release(static_cast<pymergetic_rxf_id_t>(object));
    }
};

} // namespace pymergetic::rxf::object::words::header::lock

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_LOCK_HPP */
