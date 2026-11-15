/* The identity words' python face: the scan, the find, the circle.
 *
 * THE WORDS REGISTER THEMSELVES: this file sits beside the identity doors
 * and binds them at the identity submodule - the folder that owns the
 * doors registers them. */

#include "pymergetic/rxf/object/words/identity/identity.h"

#include <nanobind/nanobind.h>

#include "pymergetic/rxf/__bind__.hpp"

namespace nb = nanobind;


void pymergetic_rxf_object_bind_words_identity(nb::module_ &m) {
    nb::module_ identity = m.def_submodule("identity", "the id asks: place, find, unlink");

    identity.def("place", [](pymergetic_rxf_band_t *arena, uint64_t id) {
        return (uint64_t)pymergetic_rxf_object_words_identity_place(
            arena->bytes.get(), (pymergetic_rxf_id_t)id);
    }, nb::arg("arena"), nb::arg("id"),
       "where the id lives, in bytes from the base - the band scan's answer");

    identity.def("find", [](pymergetic_rxf_band_t *arena, uint64_t id) {
        return (uint64_t)pymergetic_rxf_object_words_identity_find(
            arena->bytes.get(), (pymergetic_rxf_id_t)id);
    }, nb::arg("arena"), nb::arg("id"),
       "is the id in the band: its id, or 0 when dead");

    identity.def("unlink", [](pymergetic_rxf_band_t *arena, uint64_t id) {
        pymergetic_rxf_object_words_identity_unlink(
            arena->bytes.get(), (pymergetic_rxf_id_t)id);
    }, nb::arg("arena"), nb::arg("id"),
       "cut from the circle and smash: a stale id never resolves");
}
