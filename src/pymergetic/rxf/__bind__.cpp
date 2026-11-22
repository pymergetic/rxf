/* The python module `pymergetic.rxf.core`: the object model of the byte band.
 *
 * The core is C11 (the doors in the .h files, written as snippets), the C++ views are thin, and this is the python
 * face of the same doors. Nothing is decided here. One submodule per folder of the tree, named like it: `ids`,
 * `object`, `arena`; each folder's `__bind__.cpp` fills its own, and the python module of the same name
 * (pymergetic/rxf/<folder>/__init__.py) is what everybody imports. */

#include "__bind__.hpp"

namespace nb = nanobind;

NB_MODULE(core, m) {
    namespace bind = pymergetic::rxf::bind;

    m.doc() = "the object model of the byte band: ids, objects, arena";
    /* the refusals first: the other submodules throw them */
    nb::module_ object = m.def_submodule("object");
    nb::module_ ids = m.def_submodule("ids");
    nb::module_ arena = m.def_submodule("arena");
    bind::bind_object(object);
    bind::bind_ids(ids);
    bind::bind_arena(arena);
}
