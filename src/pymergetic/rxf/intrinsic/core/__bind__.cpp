/* pymergetic.rxf.intrinsic.core — the python binding of the core
 * doors.
 *
 * Each package's __bind__.cpp includes the leaf headers directly —
 * the headers are plain C, no wrapper needed (docs/specs/
 * architecture/plan.md — Reuse). The binding fills the submodule
 * pymergetic.rxf.core.<leaf>; the __init__.py of the package
 * exports the names.
 *
 * The bytes law: an object travels as a bytearray (a pointer into
 * the band, never a copy), answers as plain values — the canonical
 * types of the call border (docs/specs/architecture/intrinsics.md
 * — Canonical types).
 */
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/bytes_set.h"
#include "pymergetic/rxf/intrinsic/core/len_get.h"
#include "pymergetic/rxf/intrinsic/core/measure.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"

#include <nanobind/nanobind.h>

#include <cstdint>

namespace nb = nanobind;

/* The door argument: a pointer into the band. The bytearray keeps
 * its own bytes — the binding reads and writes them in place, the
 * way the doors read the band. */
static uint8_t *obj_at(nb::bytearray &band, size_t off) {
    if (off >= band.size()) {
        throw nb::index_error("object offset past the end of the band");
    }
    return static_cast<uint8_t *>(band.data()) + off;
}

static size_t to_size(nb::handle h) {
    return static_cast<size_t>(nb::cast<uint64_t>(h));
}

NB_MODULE(core, m) {
    m.doc() = "The C faces of pymergetic.rxf: one submodule per package of the tree.";

    /* the package pymergetic.rxf.intrinsic.core — the core doors.
     * The submodule path mirrors the package path
     * (docs/specs/architecture/module-layout.md): the python face
     * pymergetic.rxf.intrinsic.core exports exactly these names. */
    nb::module_ intrinsic_m = m.def_submodule("intrinsic", "the floor package");
    nb::module_ core_m = intrinsic_m.def_submodule("core", "the object doors");

    /* the which-constants of the doors — the same names the C and
     * the C++ face carry (len_get.h, bytes_get.h, bytes_set.h) */
    core_m.attr("len_size") = (uint64_t)pymergetic_rxf_intrinsic_core_len_size;
    core_m.attr("len_payload") = (uint64_t)pymergetic_rxf_intrinsic_core_len_payload;
    core_m.attr("len_trash") = (uint64_t)pymergetic_rxf_intrinsic_core_len_trash;
    core_m.attr("len_name") = (uint64_t)pymergetic_rxf_intrinsic_core_len_name;
    core_m.attr("bytes_payload") = (uint64_t)pymergetic_rxf_intrinsic_core_bytes_payload;
    core_m.attr("bytes_name") = (uint64_t)pymergetic_rxf_intrinsic_core_bytes_name;
    core_m.attr("bytes_set_payload") = (uint64_t)pymergetic_rxf_intrinsic_core_bytes_set_payload;
    core_m.attr("bytes_set_name") = (uint64_t)pymergetic_rxf_intrinsic_core_bytes_set_name;

    /* measure: the whole-object size arithmetic */
    core_m.def(
        "measure",
        [](nb::bytearray &band, nb::handle off) -> nb::object {
            uint64_t size = 0;
            if (pymergetic_rxf_intrinsic_core_measure(obj_at(band, to_size(off)), &size) != 0) {
                return nb::none();
            }
            return nb::int_(size);
        },
        nb::arg("band"),
        nb::arg("off"),
        "The size of the object at off: gate to end, padded to 8. None on a malformed header."
    );

    /* word_get: one word by its caps bit */
    core_m.def(
        "word_get",
        [](nb::bytearray &band, nb::handle off, nb::handle caps_k, nb::handle bit) -> nb::object {
            uint64_t value = 0;
            if (pymergetic_rxf_intrinsic_core_word_get(
                    obj_at(band, to_size(off)),
                    static_cast<uint8_t>(to_size(caps_k)),
                    static_cast<uint8_t>(to_size(bit)),
                    &value
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(value);
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("caps_k"),
        nb::arg("bit"),
        "The word the caps bit (caps byte caps_k, mask bit) switches on. None when the bit is clear."
    );

    /* word_set: the write side */
    core_m.def(
        "word_set",
        [](nb::bytearray &band, nb::handle off, nb::handle caps_k, nb::handle bit, nb::handle value)
            -> bool {
            return pymergetic_rxf_intrinsic_core_word_set(
                       obj_at(band, to_size(off)),
                       static_cast<uint8_t>(to_size(caps_k)),
                       static_cast<uint8_t>(to_size(bit)),
                       nb::cast<uint64_t>(value)
                   )
                == 0;
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("caps_k"),
        nb::arg("bit"),
        nb::arg("value"),
        "Write the word the caps bit switches on. False on a malformed header or a clear bit."
    );

    /* len_get: the small length fields */
    core_m.def(
        "len_get",
        [](nb::bytearray &band, nb::handle off, nb::handle which) -> nb::object {
            uint64_t value = 0;
            if (pymergetic_rxf_intrinsic_core_len_get(
                    obj_at(band, to_size(off)),
                    static_cast<pymergetic_rxf_intrinsic_core_len_which_t>(to_size(which)),
                    &value
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(value);
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("which"),
        "A length field: 0 size, 1 payload, 2 trash, 3 name. None when the field is off."
    );

    /* bytes_get: a byte range out. The length first (the walk is
     * cheap), then one copy into a fresh bytearray. */
    core_m.def(
        "bytes_get",
        [](nb::bytearray &band, nb::handle off, nb::handle which) -> nb::object {
            uint8_t *obj = obj_at(band, to_size(off));
            pymergetic_rxf_intrinsic_core_layout_t lay;
            if (pymergetic_rxf_intrinsic_core_layout_read(obj, &lay) != 0) {
                return nb::none();
            }
            size_t len = (to_size(which) == 0u) ? lay.payload_bytes : lay.name_bytes;
            if (len > band.size()) { /* a length past the band: malformed */
                return nb::none();
            }
            nb::bytearray out(nullptr, len);
            if (len != 0u) {
                if (pymergetic_rxf_intrinsic_core_bytes_get(
                        obj,
                        static_cast<pymergetic_rxf_intrinsic_core_bytes_which_t>(to_size(which)),
                        static_cast<uint8_t *>(out.data()),
                        len
                    )
                    < 0) {
                    return nb::none();
                }
            }
            return nb::bytes(out.data(), out.size());
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("which"),
        "A byte range as bytes: 0 payload, 1 name. None on a malformed header."
    );

    /* bytes_set: a byte range in */
    core_m.def(
        "bytes_set",
        [](nb::bytearray &band, nb::handle off, nb::handle which, nb::bytes &src) -> nb::object {
            int64_t n = pymergetic_rxf_intrinsic_core_bytes_set(
                obj_at(band, to_size(off)),
                static_cast<pymergetic_rxf_intrinsic_core_bytes_set_which_t>(to_size(which)),
                reinterpret_cast<const uint8_t *>(src.data()),
                src.size()
            );
            if (n < 0) {
                return nb::none();
            }
            return nb::int_(n);
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("which"),
        nb::arg("src"),
        "Copy src into the range: 0 payload, 1 name. The range must have the room. None on a malformed header."
    );
}
