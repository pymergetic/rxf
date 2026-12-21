/* pymergetic.rxf.intrinsic.bootstrap — the python binding of the
 * seat & band build.
 *
 * The binder fills the submodule pymergetic.rxf.core.intrinsic.
 * bootstrap (the root __bind__.cpp hands it in); the __init__.py
 * of the package exports the names. The headers are plain C, no
 * wrapper needed (docs/specs/architecture/plan.md — Reuse).
 */
#include "pymergetic/rxf/intrinsic/bootstrap/__bind__.hpp"

#include "pymergetic/rxf/intrinsic/bootstrap/pack.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/bootstrap/unpack.h"

#include <nanobind/nanobind.h>

#include <cstdint>

namespace nb = nanobind;

namespace pymergetic::rxf::intrinsic::bootstrap {

void __bind__(nb::module_ &boot_m) {
    boot_m.doc() = "The seat & band build of pymergetic.rxf: pack, unpack, setup.";

    /* unpack: open a packed image — find the band inside loader bytes */
    boot_m.def(
        "unpack",
        [](nb::bytearray &image) -> nb::object {
            pymergetic_rxf_intrinsic_bootstrap_unpacked_t unpacked;
            if (pymergetic_rxf_intrinsic_bootstrap_unpack(
                    static_cast<const uint8_t *>(image.data()), image.size(), &unpacked
                )
                != 0) {
                return nb::none();
            }
            nb::dict out;
            out["band_off"] = nb::int_(unpacked.band_off);
            out["world_offset"] = nb::int_(unpacked.opened.world_offset);
            out["world_size"] = nb::int_(unpacked.opened.world_size);
            out["world_mint"] = nb::int_(unpacked.opened.world_mint);
            out["world_end"] = nb::int_(unpacked.opened.world_end);
            out["border_weight"] = nb::int_(unpacked.opened.border_weight);
            return out;
        },
        nb::arg("image"),
        "Open a packed image: find the band inside the loader bytes, check the stamp, answer the"
        " world words. None when the image holds no band."
    );

    /* pack: lay a band into an image with loader bytes in front */
    boot_m.def(
        "pack",
        [](nb::bytearray &image, nb::handle seat_len, nb::bytes &band) -> nb::object {
            size_t seat = static_cast<size_t>(nb::cast<uint64_t>(seat_len));
            size_t band_off = 0;
            if (pymergetic_rxf_intrinsic_bootstrap_pack(
                    static_cast<uint8_t *>(image.data()), image.size(), seat,
                    reinterpret_cast<const uint8_t *>(band.data()), band.size(), &band_off
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(band_off);
        },
        nb::arg("image"),
        nb::arg("seat_len"),
        nb::arg("band"),
        "Lay a band behind seat_len loader bytes: [seat][band]. Answers the band offset."
        " None when the room is missing."
    );

    /* setup: make a fresh band usable */
    boot_m.def(
        "setup",
        [](nb::bytearray &band, nb::handle frontier, nb::handle world_offset) -> bool {
            return pymergetic_rxf_intrinsic_bootstrap_setup(
                       static_cast<uint8_t *>(band.data()), band.size(),
                       static_cast<size_t>(nb::cast<uint64_t>(frontier)),
                       nb::cast<uint64_t>(world_offset)
                   )
                == 0;
        },
        nb::arg("band"),
        nb::arg("frontier"),
        nb::arg("world_offset"),
        "Make a fresh band usable: world.offset, the index pairs from a walk, freeze."
        " False when it fails."
    );

    /* setup_arch: the self-build — compile the floor's sources for an arch */
    boot_m.def(
        "setup_arch",
        [](nb::bytearray &band, nb::handle frontier, nb::handle world_offset,
           nb::handle arch_id) -> nb::object {
            uint64_t compiled = 0;
            if (pymergetic_rxf_intrinsic_bootstrap_setup_arch(
                    static_cast<uint8_t *>(band.data()), band.size(),
                    static_cast<size_t>(nb::cast<uint64_t>(frontier)),
                    nb::cast<uint64_t>(world_offset), nb::cast<uint64_t>(arch_id), &compiled
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(compiled);
        },
        nb::arg("band"),
        nb::arg("frontier"),
        nb::arg("world_offset"),
        nb::arg("arch_id"),
        "The self-build: compile the floor's sources for an arch (every Impl's"
        " code.source.text names its Source), lay the Binary, write the pair."
        " Answers how many units compiled. None when the band is malformed."
    );
}

} /* namespace pymergetic::rxf::intrinsic::bootstrap */
