/* pymergetic.rxf — the extension module pymergetic.rxf.core.
 *
 * One NB_MODULE builds the submodule tree: intrinsic.core (the
 * core doors), intrinsic.band (the band reader). Each package's
 * binder lives in its folder (module-layout.md — the submodule
 * path mirrors the package path); this root declares the tree and
 * hands each package its submodule.
 */
#include "pymergetic/rxf/__bind__.hpp"

#include "pymergetic/rxf/intrinsic/band/__bind__.hpp"
#include "pymergetic/rxf/intrinsic/bootstrap/__bind__.hpp"
#include "pymergetic/rxf/intrinsic/compiler/__bind__.hpp"
#include "pymergetic/rxf/intrinsic/core/__bind__.hpp"
#include "pymergetic/rxf/intrinsic/edition/__bind__.hpp"
#include "pymergetic/rxf/intrinsic/flow/__bind__.hpp"
#include "pymergetic/rxf/intrinsic/index/__bind__.hpp"
#include "pymergetic/rxf/intrinsic/op/__bind__.hpp"

namespace nb = nanobind;

NB_MODULE(core, m) {
    m.doc() = "The C faces of pymergetic.rxf: one submodule per package of the tree.";

    nb::module_ intrinsic_m = m.def_submodule("intrinsic", "the floor package");
    nb::module_ core_m = intrinsic_m.def_submodule("core", "the object doors");
    pymergetic::rxf::intrinsic::core::__bind__(core_m);
    nb::module_ band_m = intrinsic_m.def_submodule("band", "the band reader & writer");
    pymergetic::rxf::intrinsic::band::__bind__(band_m);
    nb::module_ index_m = intrinsic_m.def_submodule("index", "the id & index machinery");
    pymergetic::rxf::intrinsic::index::__bind__(index_m);
    nb::module_ boot_m = intrinsic_m.def_submodule("bootstrap", "the seat & band build");
    pymergetic::rxf::intrinsic::bootstrap::__bind__(boot_m);
    nb::module_ cmp_m = intrinsic_m.def_submodule("compiler", "the compiler");
    pymergetic::rxf::intrinsic::compiler::__bind__(cmp_m);
    nb::module_ flow_m = intrinsic_m.def_submodule("flow", "the composed-function runner");
    pymergetic::rxf::intrinsic::flow::__bind__(flow_m);
    nb::module_ ed_m = intrinsic_m.def_submodule("edition", "the version & editions");
    pymergetic::rxf::intrinsic::edition::__bind__(ed_m);
    nb::module_ op_m = intrinsic_m.def_submodule("op", "the operator doors");
    pymergetic::rxf::intrinsic::op::__bind__(op_m);
}
