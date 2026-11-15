/* The rxf Python seat's root: the module, the arena, the band.
 *
 * DECENTRAL REGISTRATION: every folder carries its own __bind__.cpp and
 * registers its doors at its own submodule. THE RAW BUILDING BLOCKS ONLY:
 * the root's face, the identity's asks, the ring's pushes - the tree grows
 * from here, one ready thing at a time. */

#include <nanobind/nanobind.h>

namespace nb = nanobind;

/* the shared forward declarations: each folder's __bind__.cpp fills these in */
void pymergetic_rxf_object_bind_root(nb::module_ &m);
void pymergetic_rxf_object_bind_words_identity(nb::module_ &m);
void pymergetic_rxf_object_bind_words_ring(nb::module_ &m);

NB_MODULE(rxf, m) {
    m.doc() = "The RXF object model: the raw building blocks - the root and its words.";

    /* the root's face: the arena, the world's doors */
    pymergetic_rxf_object_bind_root(m);

    /* the words' faces: identity's scan, ring's pushes */
    pymergetic_rxf_object_bind_words_identity(m);
    pymergetic_rxf_object_bind_words_ring(m);
}
