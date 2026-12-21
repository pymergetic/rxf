/* pymergetic.rxf.intrinsic.flow — the binder declaration.
 *
 * The leaf binder fills the submodule pymergetic.rxf.core.intrinsic.
 * flow (see ../../__bind__.cpp); the python face __init__.py of
 * the package exports the names.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_FLOW_BIND_HPP
#define PYMERGETIC_RXF_INTRINSIC_FLOW_BIND_HPP

#include <nanobind/nanobind.h>

namespace pymergetic::rxf::intrinsic::flow {
void __bind__(nanobind::module_ &m);
}

#endif /* PYMERGETIC_RXF_INTRINSIC_FLOW_BIND_HPP */
