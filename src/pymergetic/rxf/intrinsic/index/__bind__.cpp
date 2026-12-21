/* pymergetic.rxf.intrinsic.index — the python binding of the id &
 * index machinery.
 *
 * The binder fills the submodule pymergetic.rxf.core.intrinsic.
 * index (the root __bind__.cpp hands it in); the __init__.py of
 * the package exports the names. The headers are plain C, no
 * wrapper needed (docs/specs/architecture/plan.md — Reuse).
 */
#include "pymergetic/rxf/intrinsic/index/__bind__.hpp"

#include "pymergetic/rxf/intrinsic/index/build.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/next.h"

#include <nanobind/nanobind.h>

#include <cstdint>

namespace nb = nanobind;

namespace pymergetic::rxf::intrinsic::index {

void __bind__(nb::module_ &index_m) {
    index_m.doc() = "The id & index machinery of pymergetic.rxf: lookup, next, build.";

    /* lookup: the id of an object to its band offset, the fast door */
    index_m.def(
        "lookup",
        [](nb::bytearray &band, nb::handle id) -> nb::object {
            size_t off = 0;
            if (pymergetic_rxf_intrinsic_index_lookup(
                    static_cast<const uint8_t *>(band.data()), band.size(),
                    nb::cast<uint64_t>(id), &off
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(off);
        },
        nb::arg("band"),
        nb::arg("id"),
        "The band offset of an id through the alloc pairs. None when the id is not in the band."
    );

    /* next: the next fresh id (the world word names the frontier) */
    index_m.def(
        "next",
        [](nb::bytearray &band) -> nb::object {
            uint64_t id = 0;
            if (pymergetic_rxf_intrinsic_index_next(
                    static_cast<const uint8_t *>(band.data()), band.size(), &id
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(id);
        },
        nb::arg("band"),
        "The next fresh id (band.world.mint). None when the root carries no mint word."
    );

    /* mint: take the next id and move the frontier (a root edit —
     * the caller holds the root's gate lock) */
    index_m.def(
        "mint",
        [](nb::bytearray &band) -> nb::object {
            uint64_t id = 0;
            if (pymergetic_rxf_intrinsic_index_mint(
                    static_cast<uint8_t *>(band.data()), band.size(), &id
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(id);
        },
        nb::arg("band"),
        "Take the next fresh id and move the frontier. None on a malformed root."
    );

    /* build: the pairs of the band as it stands (what save writes
     * into the tables). The frontier names where the band ends. */
    index_m.def(
        "build",
        [](nb::bytearray &band, nb::handle frontier) -> nb::object {
            size_t end = static_cast<size_t>(nb::cast<uint64_t>(frontier));
            if (end > band.size()) {
                return nb::none();
            }
            /* the seed's root holds 512 pairs; the binding answers
             * the pairs it found, up to the walk's room */
            static const size_t room = 512;
            uint64_t pairs[2 * 512];
            pymergetic_rxf_intrinsic_index_built_t built;
            if (pymergetic_rxf_intrinsic_index_build_collect(
                    static_cast<const uint8_t *>(band.data()), end, pairs, room, &built
                )
                != 0) {
                return nb::none();
            }
            nb::list out;
            for (uint64_t i = 0; i < built.count; ++i) {
                out.append(nb::make_tuple(pairs[2 * i], pairs[2 * i + 1]));
            }
            return out;
        },
        nb::arg("band"),
        nb::arg("frontier"),
        "The id/offset pairs of every object that carries identity.me, in rising id order."
        " None on a malformed band."
    );
}

} /* namespace pymergetic::rxf::intrinsic::index */
