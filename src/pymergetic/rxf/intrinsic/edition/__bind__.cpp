/* pymergetic.rxf.intrinsic.edition — the python binding of the
 * version & editions cluster.
 *
 * The binder fills the submodule pymergetic.rxf.core.intrinsic.
 * edition (the root __bind__.cpp hands it in); the __init__.py
 * of the package exports the names. The headers are plain C, no
 * wrapper needed (docs/specs/architecture/plan.md — Reuse).
 */
#include "pymergetic/rxf/intrinsic/edition/__bind__.hpp"

#include "pymergetic/rxf/intrinsic/edition/__init__.h"
#include "pymergetic/rxf/intrinsic/edition/make.h"
#include "pymergetic/rxf/intrinsic/edition/move.h"
#include "pymergetic/rxf/intrinsic/edition/release.h"

#include <nanobind/nanobind.h>

#include <cstdint>

namespace nb = nanobind;

namespace pymergetic::rxf::intrinsic::edition {

void __bind__(nb::module_ &ed_m) {
    ed_m.doc() = "The version & editions of pymergetic.rxf: make, move, release.";

    /* make: a new Impl beside the current in the Face's ring */
    ed_m.def(
        "make",
        [](nb::bytearray &band, nb::handle frontier, nb::handle face_id,
           nb::object extra_words, nb::object payload) -> nb::object {
            size_t front = static_cast<size_t>(nb::cast<uint64_t>(frontier));
            uint64_t extra[64];
            unsigned nextra = 0u;
            if (!extra_words.is_none()) {
                nb::list words = nb::cast<nb::list>(extra_words);
                nextra = static_cast<unsigned>(len(words));
                if (nextra > 64u) {
                    return nb::none();
                }
                for (unsigned i = 0u; i < nextra; ++i) {
                    extra[i] = nb::cast<uint64_t>(words[i]);
                }
            }
            /* the payload (round 12): a composed function's later
             * edition IS a step stream — bytes */
            const uint8_t *payload_bytes = nullptr;
            size_t payload_len = 0u;
            nb::bytes payload_holder;
            if (!payload.is_none()) {
                payload_holder = nb::cast<nb::bytes>(payload);
                payload_bytes = static_cast<const uint8_t *>(payload_holder.data());
                payload_len = payload_holder.size();
            }
            pymergetic_rxf_intrinsic_edition_made_t made;
            if (pymergetic_rxf_intrinsic_edition_make(
                    static_cast<uint8_t *>(band.data()), band.size(), &front,
                    nb::cast<uint64_t>(face_id), (nextra != 0u) ? extra : nullptr, nextra,
                    payload_bytes, payload_len, &made
                )
                != 0) {
                return nb::none();
            }
            nb::dict d;
            d["impl_id"] = nb::int_(made.impl_id);
            d["impl_off"] = nb::int_(made.impl_off);
            d["frontier"] = nb::int_(front);
            return d;
        },
        nb::arg("band"),
        nb::arg("frontier"),
        nb::arg("face_id"),
        nb::arg("extra_words") = nb::none(),
        nb::arg("payload") = nb::none(),
        "Lay a new Impl of the Face: the edition ring takes it before head;"
        " current does NOT move (move's job). payload (round 12): the Impl's"
        " payload bytes — a composed function's later edition IS a step"
        " stream. Answers {'impl_id', 'impl_off', 'frontier'}. None when the"
        " Face does not resolve."
    );

    /* move: swing version.face.current to the Impl */
    ed_m.def(
        "move",
        [](nb::bytearray &band, nb::handle face_id, nb::handle impl_id) -> bool {
            return pymergetic_rxf_intrinsic_edition_move(
                       static_cast<uint8_t *>(band.data()), band.size(),
                       nb::cast<uint64_t>(face_id), nb::cast<uint64_t>(impl_id)
                   )
                == 0;
        },
        nb::arg("band"),
        nb::arg("face_id"),
        nb::arg("impl_id"),
        "Move version.face.current of the Face to the Impl (the live bind's"
        " swing). False when either id does not resolve or the Impl binds"
        " another Face."
    );

    /* release: unhook the Impl from the ring */
    ed_m.def(
        "release",
        [](nb::bytearray &band, nb::handle impl_id) -> bool {
            return pymergetic_rxf_intrinsic_edition_release(
                       static_cast<uint8_t *>(band.data()), band.size(),
                       nb::cast<uint64_t>(impl_id)
                   )
                == 0;
        },
        nb::arg("band"),
        nb::arg("impl_id"),
        "Unhook the Impl from its Face's edition ring. The laws: the reverse"
        " count must be 0 and the Impl must not be current. False when the"
        " laws refuse."
    );
}

} /* namespace pymergetic::rxf::intrinsic::edition */
