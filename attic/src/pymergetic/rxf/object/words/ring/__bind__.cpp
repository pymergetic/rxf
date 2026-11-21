/* The ring's python face: the next child, the unhook, the find by name. */

#include "pymergetic/rxf/object/words/ring/ring.h"

#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>

#include "pymergetic/rxf/__bind__.hpp"

#include <optional>
#include <string>

namespace nb = nanobind;

void pymergetic_rxf_object_bind_words_ring(nb::module_ &m) {
    nb::module_ ring = m.def_submodule("ring", "the place among the children of a parent");

    ring.def("next",
             [](pymergetic_rxf_band_t *arena, uint64_t member) {
                 uint64_t next;
                 pymergetic_rxf_bind_check(
                     pymergetic_rxf_object_words_ring_next(arena->bytes.get(), member, &next));
                 return next;
             },
             nb::arg("arena"), nb::arg("member"),
             "the next child in the ring, the first one again when the round is over");

    ring.def("unhook",
             [](pymergetic_rxf_band_t *arena, uint64_t child) {
                 pymergetic_rxf_bind_check(
                     pymergetic_rxf_object_words_ring_unhook(arena->bytes.get(), child));
             },
             nb::arg("arena"), nb::arg("child"),
             "cut a child out of its ring: its neighbours point at each other");

    ring.def("find",
             [](pymergetic_rxf_band_t *arena, uint64_t holder, const std::string &name)
                 -> std::optional<uint64_t> {
                 uint64_t member;
                 int32_t status = pymergetic_rxf_object_words_ring_find(
                     arena->bytes.get(), holder,
                     reinterpret_cast<const uint8_t *>(name.data()), name.size(), &member);
                 if (status == pymergetic_rxf_object_status_missing) {
                     return std::nullopt;
                 }
                 pymergetic_rxf_bind_check(status);
                 return member;
             },
             nb::arg("arena"), nb::arg("holder"), nb::arg("name"),
             "the child of a holder with that name; None when there is none");
}
