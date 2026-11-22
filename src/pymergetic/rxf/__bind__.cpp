/* The python module `pymergetic.rxf.core`: the object model of the byte band.
 *
 * The core is C11 (the doors in the .h files, written as snippets), the C++
 * views are thin, and this is the python face of the same doors. Nothing is
 * decided here. */

#include "__bind__.hpp"

#include "arena/__init__.h"
#include "ids/__init__.h"
#include "object/status.h"

#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/vector.h>

#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace nb = nanobind;

namespace pymergetic::rxf::bind {

namespace {

const char *const word_names[pymergetic_rxf_object_word_count] = {
    "ring_parent", "ring_prev", "ring_next",
    "identity_me", "identity_prev", "identity_next",
    "hold_head", "hold_count",
    "alloc_weight", "alloc_span", "alloc_prev", "alloc_next",
    "magic", "alloc_reserve",
    "version_current", "version_back", "version_prev", "version_next",
    "acl_allow", "acl_deny",
};

struct id_row {
    const char *name;
    uint64_t value;
};

#define ID(NAME, VALUE) {NAME, pymergetic_rxf_ids_##VALUE}
const id_row id_rows[] = {
    ID("ROOT", root), ID("PYMERGETIC", pymergetic), ID("RXF", rxf), ID("TYPES", types),
    ID("TYPE", type), ID("MODULE", module), ID("ROOT_TYPE", root_type), ID("BORDER", border),
    ID("UINT", uint), ID("U8", u8), ID("U16", u16), ID("U32", u32), ID("U64", u64),
    ID("INT", int), ID("I8", i8), ID("I16", i16), ID("I32", i32), ID("I64", i64),
    ID("FLOAT", float), ID("F32", f32), ID("F64", f64), ID("BOOL", bool),
    ID("BYTES", bytes), ID("STRING", string), ID("LIST", list), ID("MAP", map),
    ID("CLASS", class), ID("FUNCTION", function), ID("NONE", none), ID("REF", ref),
    ID("STRUCT", struct), ID("METHOD", method), ID("INTRINSIC", intrinsic), ID("FIELD", field),
    ID("IMAGE", image), ID("ORIGINAL", original), ID("CHANGED", changed),
    ID("STATE", state), ID("REGISTERS", registers), ID("INDEX", index),
    ID("TEMP", temp),
};
#undef ID

} // namespace

const char *status_name(int32_t status) {
    switch (status) {
    case pymergetic_rxf_object_status_ok: return "ok";
    case pymergetic_rxf_object_status_cut: return "cut";
    case pymergetic_rxf_object_status_gate: return "gate";
    case pymergetic_rxf_object_status_width: return "width";
    case pymergetic_rxf_object_status_reserved: return "reserved";
    case pymergetic_rxf_object_status_length: return "length";
    case pymergetic_rxf_object_status_invalid: return "invalid";
    case pymergetic_rxf_object_status_no_space: return "no_space";
    case pymergetic_rxf_object_status_missing: return "missing";
    case pymergetic_rxf_object_status_broken: return "broken";
    case pymergetic_rxf_object_status_busy: return "busy";
    default: return "unknown";
    }
}

void check(int32_t status) {
    if (status == pymergetic_rxf_object_status_busy) {
        throw busy_error(std::string("refused: ") + status_name(status));
    }
    if (status != pymergetic_rxf_object_status_ok) {
        throw error(std::string("refused: ") + status_name(status));
    }
}

/* the roles 20 and up have no name: `role_20` ... `role_61`, a word that every reader finds the place of */
const char *word_name(unsigned role) {
    static const std::vector<std::string> extension = [] {
        std::vector<std::string> names;
        for (unsigned r = pymergetic_rxf_object_word_count; r < pymergetic_rxf_object_role_limit; r++) {
            names.push_back("role_" + std::to_string(r));
        }
        return names;
    }();
    if (role < pymergetic_rxf_object_word_count) {
        return word_names[role];
    }
    return role < pymergetic_rxf_object_role_limit ? extension[role - pymergetic_rxf_object_word_count].c_str() : "?";
}

unsigned role_of(const std::string &name) {
    for (unsigned role = 0; role < pymergetic_rxf_object_role_limit; role++) {
        if (name == word_name(role)) {
            return role;
        }
    }
    throw nb::value_error(("no such word: " + name).c_str());
}

} // namespace pymergetic::rxf::bind

NB_MODULE(core, m) {
    namespace bind = pymergetic::rxf::bind;

    m.doc() = "the object model of the byte band: arena, objects, forms";
    /* the constructor registers the python exception and the translation from bind::error */
    nb::exception<bind::error> object_error(m, "ObjectError", PyExc_ValueError);
    /* registered after its base: the more special translation is tried first */
    nb::exception<bind::busy_error>(m, "BusyError", object_error);
    nb::exception<bind::stale_error>(m, "StaleViewError", object_error);

    nb::module_ ids = m.def_submodule("ids", "the ids of the objects that exist from the start");
    for (const bind::id_row &row : bind::id_rows) {
        ids.attr(row.name) = row.value;
    }

    /* the words: name, caps byte, bit - in the order of the bits */
    std::vector<std::tuple<std::string, unsigned, unsigned>> words;
    for (unsigned role = 0; role < pymergetic_rxf_object_word_count; role++) {
        words.emplace_back(
            bind::word_name(role), pymergetic_rxf_object_word_byte(role), pymergetic_rxf_object_word_bit(role));
    }
    m.def("words", [words] { return words; },
          "the words: name, caps byte and bit of each, in the order of the bits");

    m.def("status_name", [](int32_t status) { return std::string(bind::status_name(status)); },
          nb::arg("status"), "the name of a status the core answers");
    m.attr("ROLE_EXT_FIRST") = static_cast<uint64_t>(pymergetic_rxf_object_role_ext_first);
    m.attr("ROLE_LIMIT") = static_cast<uint64_t>(pymergetic_rxf_object_role_limit);
    m.attr("REGISTER_WEIGHT") = static_cast<uint64_t>(PYMERGETIC_RXF_ARENA_REGISTER_WEIGHT);
    m.attr("INDEX_WEIGHT") = static_cast<uint64_t>(PYMERGETIC_RXF_ARENA_INDEX_WEIGHT);
    m.attr("EXT_MAX") = static_cast<uint64_t>(pymergetic_rxf_object_ext_max);
    m.attr("GATE_LOCK") = static_cast<uint64_t>(pymergetic_rxf_object_gate_lock);
    m.attr("GATE_EXT") = static_cast<uint64_t>(pymergetic_rxf_object_gate_ext);
    m.attr("FIXED_IDS") = static_cast<uint64_t>(pymergetic_rxf_arena_fixed_ids);
    m.attr("FIELD_NUMBER") = static_cast<uint64_t>(pymergetic_rxf_arena_field_number);
    m.attr("FIELD_ID") = static_cast<uint64_t>(pymergetic_rxf_arena_field_id);
    m.attr("FIELD_NO_RUN") = static_cast<uint64_t>(PYMERGETIC_RXF_ARENA_FIELD_NO_RUN);

    bind::bind_object(m);
    bind::bind_arena(m);
}
