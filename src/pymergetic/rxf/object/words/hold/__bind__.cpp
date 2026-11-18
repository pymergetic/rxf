/* The hold words' python face: the first child and the count. */

#include "pymergetic/rxf/object/words/hold/hold.h"

#include <nanobind/nanobind.h>

#include "pymergetic/rxf/__bind__.hpp"

namespace nb = nanobind;

void pymergetic_rxf_object_bind_words_hold(nb::module_ &m) {
    nb::module_ hold = m.def_submodule("hold", "the children an object holds");

    hold.def("first",
             [](pymergetic_rxf_band_t *arena, uint64_t holder) {
                 uint64_t head;
                 pymergetic_rxf_bind_check(
                     pymergetic_rxf_object_words_hold_first(arena->bytes.get(), holder, &head));
                 return head;
             },
             nb::arg("arena"), nb::arg("holder"),
             "the first child of a holder, 0 when it holds nothing");

    hold.def("count",
             [](pymergetic_rxf_band_t *arena, uint64_t holder) {
                 uint64_t count;
                 pymergetic_rxf_bind_check(
                     pymergetic_rxf_object_words_hold_count(arena->bytes.get(), holder, &count));
                 return count;
             },
             nb::arg("arena"), nb::arg("holder"), "how many children a holder holds (the cache)");
}
