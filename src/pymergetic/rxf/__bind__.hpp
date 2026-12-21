/* pymergetic.rxf — the binding declarations of the extension.
 *
 * One NB_MODULE (the root __bind__.cpp) builds the submodule tree
 * of the extension pymergetic.rxf.core; each package contributes
 * its binder and the root calls it with the package's submodule
 * (docs/specs/architecture/module-layout.md: the submodule path
 * mirrors the package path).
 */
#ifndef PYMERGETIC_RXF_BIND_HPP
#define PYMERGETIC_RXF_BIND_HPP

#include <nanobind/nanobind.h>

namespace pymergetic::rxf::intrinsic::core {
void __bind__(nanobind::module_ &m);
}

namespace pymergetic::rxf::intrinsic::band {
void __bind__(nanobind::module_ &m);
}

namespace pymergetic::rxf::intrinsic::bootstrap {
void __bind__(nanobind::module_ &m);
}

namespace pymergetic::rxf::intrinsic::compiler {
void __bind__(nanobind::module_ &m);
}

namespace pymergetic::rxf::intrinsic::index {
void __bind__(nanobind::module_ &m);
}

#endif /* PYMERGETIC_RXF_BIND_HPP */
