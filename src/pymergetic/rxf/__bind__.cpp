/* The rxf Python seat's root: the module, the arena, the objects.
 *
 * Decentral registration: every folder carries its own __bind__.cpp and
 * registers its doors at its own submodule. This file only calls them. */

#include <nanobind/nanobind.h>

namespace nb = nanobind;

/* the folders' registrations, each defined in the __bind__.cpp beside its doors */
void pymergetic_rxf_object_bind(nb::module_ &m);
void pymergetic_rxf_object_bind_words_header(nb::module_ &m);
void pymergetic_rxf_object_bind_words_hold(nb::module_ &m);
void pymergetic_rxf_object_bind_words_identity(nb::module_ &m);
void pymergetic_rxf_object_bind_words_ring(nb::module_ &m);

NB_MODULE(rxf, m) {
    m.doc() = "The RXF object model: bytes that describe themselves, in an arena.";

    pymergetic_rxf_object_bind(m);
    pymergetic_rxf_object_bind_words_header(m);
    pymergetic_rxf_object_bind_words_hold(m);
    pymergetic_rxf_object_bind_words_identity(m);
    pymergetic_rxf_object_bind_words_ring(m);
}
