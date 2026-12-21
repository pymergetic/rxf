/* pymergetic.rxf.intrinsic.band — the python binding of the band
 * reader.
 *
 * The binder fills the submodule pymergetic.rxf.core.intrinsic.band
 * (the root __bind__.cpp hands it in); the __init__.py of the
 * package exports the names. The headers are plain C, no wrapper
 * needed (docs/specs/architecture/plan.md — Reuse).
 *
 * The bytes law: the band travels as a bytearray (a pointer into
 * the band, never a copy), answers as plain values — the canonical
 * types of the call border (docs/specs/architecture/intrinsics.md
 * — Canonical types).
 */
#include "pymergetic/rxf/intrinsic/band/__bind__.hpp"

#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/walk.h"

#include <nanobind/nanobind.h>
#include <nanobind/make_iterator.h>

#include <cstdint>

namespace nb = nanobind;

namespace pymergetic::rxf::intrinsic::band {

void __bind__(nb::module_ &band_m) {
    band_m.doc() = "The band reader of pymergetic.rxf: open, walk.";

    /* open: check the magic, answer the world words */
    band_m.def(
        "open",
        [](nb::bytearray &band) -> nb::object {
            pymergetic_rxf_intrinsic_band_opened_t opened;
            if (pymergetic_rxf_intrinsic_band_open(
                    static_cast<const uint8_t *>(band.data()), band.size(), &opened
                )
                != 0) {
                return nb::none();
            }
            nb::dict out;
            out["root_off"] = nb::int_(opened.root_off);
            out["world_offset"] = nb::int_(opened.world_offset);
            out["world_size"] = nb::int_(opened.world_size);
            out["world_mint"] = nb::int_(opened.world_mint);
            out["world_end"] = nb::int_(opened.world_end);
            out["border_weight"] = nb::int_(opened.border_weight);
            return out;
        },
        nb::arg("band"),
        "Open a band: check the magic stamp, answer the world words. None when the stamp is refused."
    );

    /* walk: step object by object — the reader of last resort.
     * The binding walks the whole band in one call and answers a
     * list of steps; the cursor itself stays a C face (the
     * streaming door for the band's own machines). */
    band_m.def(
        "walk",
        [](nb::bytearray &band) -> nb::object {
            pymergetic_rxf_intrinsic_band_walk_t cursor = {0, band.size()};
            pymergetic_rxf_intrinsic_band_step_t step;
            nb::list out;
            for (;;) {
                int rc = pymergetic_rxf_intrinsic_band_walk(
                    static_cast<const uint8_t *>(band.data()), band.size(), &cursor, &step
                );
                if (rc == 0) {
                    break; /* the frontier */
                }
                if (rc < 0) {
                    return nb::none(); /* malformed: refused */
                }
                nb::dict d;
                d["off"] = nb::int_(step.off);
                d["len"] = nb::int_(step.len);
                if (step.has_id != 0) {
                    d["id"] = nb::int_(step.id);
                } else {
                    d["id"] = nb::none();
                }
                out.append(d);
            }
            return out;
        },
        nb::arg("band"),
        "Walk the band object by object: gate, size, id — the scan under everything. None on a malformed object."
    );
}

} /* namespace pymergetic::rxf::intrinsic::band */
