/* The caps map's python face: the word roles and the bits that mean something.
 *
 * The folder that owns the map registers it: the python side reads the table
 * from here and never repeats it. */

#include "pymergetic/rxf/object/words/header/caps.h"

#include <nanobind/nanobind.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/vector.h>

#include <string>
#include <tuple>
#include <vector>

namespace nb = nanobind;

void pymergetic_rxf_object_bind_words_header(nb::module_ &m) {
    nb::module_ caps = m.def_submodule("caps", "the caps map of the byte band");

    caps.attr("BYTES") = PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_BYTES;

    caps.def("words",
             []() {
                 std::vector<std::tuple<std::string, int, int>> out;
                 for (int role = 0; role < (int)pymergetic_rxf_object_words_header_word_count; ++role) {
                     auto r = static_cast<pymergetic_rxf_object_words_header_word_t>(role);
                     out.emplace_back(pymergetic_rxf_object_words_header_caps_word_name(r),
                                      pymergetic_rxf_object_words_header_caps_word_byte(r),
                                      pymergetic_rxf_object_words_header_caps_word_bit(r));
                 }
                 return out;
             },
             "the word roles in the order of their words: (name, caps byte, bit mask)");

    caps.def("known_bits",
             [](int byte) {
                 if (byte < 0 || byte >= PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_BYTES) {
                     throw nb::index_error("a caps byte is 0 to 7");
                 }
                 return (int)pymergetic_rxf_object_words_header_caps_known_bits((uint8_t)byte);
             },
             nb::arg("byte"), "the bits of a caps byte that mean something");
}
