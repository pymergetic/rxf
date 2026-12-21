/* pymergetic.rxf.intrinsic.compiler — the binder declaration.
 *
 * The leaf binder fills the submodule pymergetic.rxf.core.intrinsic.
 * compiler (see ../../__bind__.cpp); the python face __init__.py
 * of the package exports the names.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPILER_BIND_HPP
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_BIND_HPP

#include <nanobind/nanobind.h>

namespace pymergetic::rxf::intrinsic::compiler {
void __bind__(nanobind::module_ &m);
}

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPILER_BIND_HPP */
