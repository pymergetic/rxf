/* The ring words' python face: push, unhook, find.
 *
 * THE WORDS REGISTER THEMSELVES: this file sits beside the ring doors and
 * binds them at the ring submodule - the folder that owns the doors
 * registers them. */

#include "pymergetic/rxf/object/words/ring/ring.h"

#include <nanobind/nanobind.h>

#include "pymergetic/rxf/__bind__.hpp"

namespace nb = nanobind;


void pymergetic_rxf_object_bind_words_ring(nb::module_ &m) {
    nb::module_ ring = m.def_submodule("ring", "the place among siblings");

    ring.def("push", [](pymergetic_rxf_band_t *arena, uint64_t holder, uint64_t child) {
        pymergetic_rxf_object_words_ring_push(
            arena->bytes.get(), (pymergetic_rxf_id_t)holder,
            (pymergetic_rxf_id_t)child);
    }, nb::arg("arena"), nb::arg("holder"), nb::arg("child"),
       "grow the ring: the child names its parent, the ring closes");

    ring.def("unhook", [](pymergetic_rxf_band_t *arena, uint64_t child) {
        pymergetic_rxf_object_words_ring_unhook(
            arena->bytes.get(), (pymergetic_rxf_id_t)child);
    }, nb::arg("arena"), nb::arg("child"),
       "the child hands its place to its next and stands alone");

    ring.def("find", [](pymergetic_rxf_band_t *arena, uint64_t holder, uint64_t member) {
        return (uint64_t)pymergetic_rxf_object_words_ring_find(
            arena->bytes.get(), (pymergetic_rxf_id_t)holder,
            (pymergetic_rxf_id_t)member);
    }, nb::arg("arena"), nb::arg("holder"), nb::arg("member"),
       "a member by id, walking the ring once");
}
