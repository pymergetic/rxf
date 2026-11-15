/* The ring, the C++ way: the same words and the same doors as words/ring.h, only
 * sweeter. Include either; the words do not change.
 *
 * THE NAMESPACE IS THE PATH: this file lives at pymergetic/rxf/object/words/ring.hpp,
 * so its types live at pymergetic::rxf::object::words::ring - the C name's segments
 * (pymergetic_rxf_object_words_ring) spelled as a namespace, one per folder. The C++
 * name of the C typedef is the LAST segment with _t: ring_t, in that namespace.
 *
 * PAIR WITH THE .H: nothing exists here that the .h does not have. The .h has the ring
 * words and the three doors (push, unhook, find); this file has the words as an object
 * and the same three doors as static methods - no more, no less.
 *
 * NO FIELD METHODS: the fields are inherited and public - read and write them as they
 * are (a field method that calls no C accessor adds nothing but a second name). A
 * method earns its place only when it FORWARDS to a C door: the doors below do.
 *
 * THE WORDS ARE INHERITED, not wrapped: ring_t IS the POD, and the static methods are
 * added on top. The struct stays standard-layout - a ring laid out by C reads through
 * C++ unchanged. */
 
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_RING_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_RING_HPP

#include "ring.h"
#include "../../../id/__init__.h"
#include "../../../id/__init__.hpp"

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::ring {

using id_t = pymergetic::rxf::id::id_t; /* the strong id (id/__init__.hpp), by its path */

/* THE RING'S WORDS, as an object: the POD inherited, its fields public, and the .h's
 * doors as static methods - one per declaration in the .h, the same arguments,
 * forwarding to the C door the day its body exists. */
struct ring_t : pymergetic_rxf_object_words_ring_t {
    /* pymergetic_rxf_object_words_ring_push: grow the ring - last.next = new, new.prev = last,
     * new.next = head, head.prev = new, count += 1 (the .h's rules, in one call) */
    static void push(uint8_t *arena, id_t holder, id_t child) {
        pymergetic_rxf_object_words_ring_push(arena,
                                 static_cast<pymergetic_rxf_id_t>(holder),
                                 static_cast<pymergetic_rxf_id_t>(child));
    }

    /* pymergetic_rxf_object_words_ring_unhook: a child unhooks itself - prev.next = next,
     * next.prev = prev, count -= 1; a head child hands its place to its next */
    static void unhook(uint8_t *arena, id_t child) {
        pymergetic_rxf_object_words_ring_unhook(arena, static_cast<pymergetic_rxf_id_t>(child));
    }

    /* pymergetic_rxf_object_words_ring_find: a member by its name object, 0 none */
    static id_t find(uint8_t *arena, id_t holder, id_t member) {
        return static_cast<id_t>(pymergetic_rxf_object_words_ring_find(arena,
                                 static_cast<pymergetic_rxf_id_t>(holder),
                                 static_cast<pymergetic_rxf_id_t>(member)));
    }
};

} // namespace pymergetic::rxf::object::words::ring

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_RING_HPP */
