/* pymergetic.rxf.intrinsic.op — the python binding of the
 * operator doors.
 *
 * The binder fills the submodule pymergetic.rxf.core.intrinsic.
 * op (the root __bind__.cpp hands it in); the __init__.py of the
 * package exports the names. The headers are plain C, no wrapper
 * needed (docs/specs/architecture/plan.md — Reuse).
 *
 * The word doors bind as plain (a, b) -> u64 calls. The field
 * doors take the resolved place over the band's bytes: a
 * bytearray plus the offset of the field's first byte — the
 * runner's law (the caller resolves ids and offsets, the door
 * does the word arithmetic at the place).
 */
#include "pymergetic/rxf/intrinsic/op/__bind__.hpp"

#include "pymergetic/rxf/intrinsic/op/__init__.h"
#include "pymergetic/rxf/intrinsic/op/field_get.h"
#include "pymergetic/rxf/intrinsic/op/field_set.h"
#include "pymergetic/rxf/intrinsic/op/value_copy.h"
#include "pymergetic/rxf/intrinsic/op/word_add.h"
#include "pymergetic/rxf/intrinsic/op/word_div.h"
#include "pymergetic/rxf/intrinsic/op/word_eq.h"
#include "pymergetic/rxf/intrinsic/op/word_ge.h"
#include "pymergetic/rxf/intrinsic/op/word_gt.h"
#include "pymergetic/rxf/intrinsic/op/word_le.h"
#include "pymergetic/rxf/intrinsic/op/word_lt.h"
#include "pymergetic/rxf/intrinsic/op/word_mod.h"
#include "pymergetic/rxf/intrinsic/op/word_mul.h"
#include "pymergetic/rxf/intrinsic/op/word_ne.h"
#include "pymergetic/rxf/intrinsic/op/word_neg.h"
#include "pymergetic/rxf/intrinsic/op/word_not.h"
#include "pymergetic/rxf/intrinsic/op/word_sub.h"

#include <nanobind/nanobind.h>

#include <cstdint>

namespace nb = nanobind;

namespace pymergetic::rxf::intrinsic::op {

/* one word door, bound as a plain call */
#define BIND_WORD_DOOR(leaf)                                                                      \
    m.def(                                                                                       \
        #leaf,                                                                                   \
        [](nb::handle a, nb::handle b) -> nb::int_ {                                             \
            return nb::int_(pymergetic_rxf_intrinsic_op_##leaf(                                   \
                nb::cast<uint64_t>(a), nb::cast<uint64_t>(b)                                     \
            ));                                                                                  \
        },                                                                                       \
        "word." #leaf ": the operator door over two u64 words."                                  \
    )

void __bind__(nb::module_ &m) {
    m.doc() = "The operator doors of pymergetic.rxf: word.*, field.*, value.copy.";

    /* the slot spelling (lower's alias wiring and the tests walk it) */
    m.def(
        "name_of",
        [](nb::handle slot) -> nb::object {
            const char *name = pymergetic_rxf_intrinsic_op_name_of(nb::cast<uint64_t>(slot));
            if (name == nullptr) {
                return nb::none();
            }
            return nb::str(name);
        },
        "The door spelling a slot names ('word_add', 'field_set', ...), None when the"
        " slot is not one of the operator doors."
    );

    /* the two-word doors */
    BIND_WORD_DOOR(word_add);
    BIND_WORD_DOOR(word_sub);
    BIND_WORD_DOOR(word_mul);
    BIND_WORD_DOOR(word_div);
    BIND_WORD_DOOR(word_mod);
    BIND_WORD_DOOR(word_lt);
    BIND_WORD_DOOR(word_gt);
    BIND_WORD_DOOR(word_le);
    BIND_WORD_DOOR(word_ge);
    BIND_WORD_DOOR(word_eq);
    BIND_WORD_DOOR(word_ne);

    /* word.not / word.neg: the one-word doors */
    m.def(
        "word_not",
        [](nb::handle a) -> nb::int_ {
            return nb::int_(pymergetic_rxf_intrinsic_op_word_not(nb::cast<uint64_t>(a)));
        },
        "word.not: 1 when the word is 0, else 0."
    );
    m.def(
        "word_neg",
        [](nb::handle a) -> nb::int_ {
            return nb::int_(pymergetic_rxf_intrinsic_op_word_neg(nb::cast<uint64_t>(a)));
        },
        "word.neg: the word's negation, 0 - a."
    );

    /* value.copy: the shallow copy of a value object's word */
    m.def(
        "value_copy",
        [](nb::handle v) -> nb::int_ {
            return nb::int_(pymergetic_rxf_intrinsic_op_value_copy(nb::cast<uint64_t>(v)));
        },
        "value.copy: the word itself — the shallow copy."
    );

    /* field.get: the word at the place (the band bytes at the offset) */
    m.def(
        "field_get",
        [](nb::bytearray &band, nb::handle off, nb::handle width) -> nb::int_ {
            uint8_t *at = reinterpret_cast<uint8_t *>(band.data())
                          + nb::cast<uint64_t>(off);
            return nb::int_(pymergetic_rxf_intrinsic_op_field_get(
                at, nb::cast<uint64_t>(width)
            ));
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("width"),
        "field.get: the little-endian word of width bytes at band[off] — the"
        " resolved place of a field inside an instance payload."
    );

    /* field.set: the word into the place */
    m.def(
        "field_set",
        [](nb::bytearray &band, nb::handle off, nb::handle width,
           nb::handle v) -> nb::int_ {
            uint8_t *at = reinterpret_cast<uint8_t *>(band.data())
                          + nb::cast<uint64_t>(off);
            return nb::int_(pymergetic_rxf_intrinsic_op_field_set(
                at, nb::cast<uint64_t>(width), nb::cast<uint64_t>(v)
            ));
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("width"),
        nb::arg("v"),
        "field.set: the word into width bytes at band[off], little-endian;"
        " answers v — the word it wrote."
    );
}

} /* namespace pymergetic::rxf::intrinsic::op */
