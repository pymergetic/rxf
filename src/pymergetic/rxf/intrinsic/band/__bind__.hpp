/* pymergetic.rxf.intrinsic.band — the binder declaration.
 *
 * The leaf binder fills the submodule pymergetic.rxf.core.intrinsic.
 * band (see ../../__bind__.cpp); the python face __init__.py of the
 * package exports the names.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_BAND_BIND_HPP
#define PYMERGETIC_RXF_INTRINSIC_BAND_BIND_HPP

#include <nanobind/nanobind.h>

namespace pymergetic::rxf::intrinsic::band {
void __bind__(nanobind::module_ &m);
}

#endif /* PYMERGETIC_RXF_INTRINSIC_BAND_BIND_HPP */
