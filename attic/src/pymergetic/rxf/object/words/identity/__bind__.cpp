/* The identity words' python face: where an id lives, the circle, the release. */

#include "pymergetic/rxf/object/words/identity/identity.h"

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>

#include "pymergetic/rxf/__bind__.hpp"

#include <optional>

namespace nb = nanobind;

void pymergetic_rxf_object_bind_words_identity(nb::module_ &m) {
    nb::module_ identity = m.def_submodule("identity", "the ids and the circle through them");

    identity.def("place",
                 [](pymergetic_rxf_band_t *arena, uint64_t id) -> std::optional<uint64_t> {
                     uint64_t at;
                     int32_t status =
                         pymergetic_rxf_object_words_identity_place(arena->bytes.get(), id, &at);
                     if (status == pymergetic_rxf_object_status_missing) {
                         return std::nullopt;
                     }
                     pymergetic_rxf_bind_check(status);
                     return at;
                 },
                 nb::arg("arena"), nb::arg("id"),
                 "where an id lives, in bytes from arena byte 0; None when there is no such id");

    identity.def("next",
                 [](pymergetic_rxf_band_t *arena, uint64_t id) {
                     uint64_t next;
                     pymergetic_rxf_bind_check(
                         pymergetic_rxf_object_words_identity_next(arena->bytes.get(), id, &next));
                     return next;
                 },
                 nb::arg("arena"), nb::arg("id"),
                 "the next id in the circle, 0 (the root) when the round is over");

    identity.def("unlink",
                 [](pymergetic_rxf_band_t *arena, uint64_t id) {
                     pymergetic_rxf_bind_check(
                         pymergetic_rxf_object_words_identity_unlink(arena->bytes.get(), id));
                 },
                 nb::arg("arena"), nb::arg("id"),
                 "cut an object out of the circle and mark it as a wreck: its id is never found again");
}
