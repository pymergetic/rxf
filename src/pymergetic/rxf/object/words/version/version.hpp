/* The version words, the C++ way: the .h's words as an object and the .h's doors as
 * static methods - nothing more (the pairing rule). The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_VERSION_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_VERSION_HPP

#include "version.h"
#include "../../../id/__init__.h"
#include "../../../id/__init__.hpp"
#include <cstdint> /* the doors' numbers, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::version {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE VERSION WORDS, as an object: the POD inherited, its fields public, and the .h's
 * doors as static methods - the arena first, the way every door takes its subject.
 * A READER holds, reads, and repeats while moved; a WRITER writes the change, then
 * ends. */
struct version_t : pymergetic_rxf_object_words_version_t {
    /* pymergetic_rxf_object_words_version_hold: the current version, as the reader found it */
    static uint64_t hold(uint8_t *arena, id_t object) {
        return pymergetic_rxf_object_words_version_hold(arena, static_cast<pymergetic_rxf_id_t>(object));
    }

    /* pymergetic_rxf_object_words_version_moved: 1 repeat the read, 0 the answer holds */
    static int moved(uint8_t *arena, id_t object, uint64_t held) {
        return pymergetic_rxf_object_words_version_moved(arena, static_cast<pymergetic_rxf_id_t>(object), held);
    }

    /* pymergetic_rxf_object_words_version_end: the writer wrote the change - current moves,
     * back keeps the undo's answer, next the redo's */
    static void end(uint8_t *arena, id_t object) {
        pymergetic_rxf_object_words_version_end(arena, static_cast<pymergetic_rxf_id_t>(object));
    }
};

} // namespace pymergetic::rxf::object::words::version

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_VERSION_HPP */
